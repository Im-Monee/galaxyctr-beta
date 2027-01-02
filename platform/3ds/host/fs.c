// File access for the emulated Wii disc: the game files live under sdmc:/smg/files.

#include "host.h"

#include <3ds.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#define FILES_ROOT "sdmc:/smg/files"

// libctru turns every path into the card's form in one buffer (__ctru_dev_path_buf), shared by all
// threads. The early reader opens files on its own core while the game may open, create or delete
// another one, so each call that takes a path goes through here.
static LightLock sPathLock = __LOCK_INITIALIZER;
#define WITH_PATH(call)                    \
    ({                                     \
        LightLock_Lock(&sPathLock);        \
        __typeof__(call) result_ = (call); \
        LightLock_Unlock(&sPathLock);      \
        result_;                           \
    })

// ##############################################################################################
// # Folders                                                                                    #
// #                                                                                            #
// # The game's files are the converted disc, in sdmc:/smg/files (written by the builder or the #
// # PC converter). rvl/dvd.cpp lists that tree once at startup with these functions to build   #
// # the Wii's disc file table.                                                                 #
// ##############################################################################################
const char* hostFilesRoot(void) {
    return FILES_ROOT;
}

void* hostDirOpen(const char* path) {
    return WITH_PATH(opendir(path));
}

int hostDirNext(void* dir, char* pName, unsigned long nameSize, int* pIsDir) {
    struct dirent* entry;

    while ((entry = readdir((DIR*)dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        strncpy(pName, entry->d_name, nameSize - 1);
        pName[nameSize - 1] = '\0';
        *pIsDir = entry->d_type == DT_DIR;
        return 1;
    }

    return 0;
}

void hostDirClose(void* dir) {
    closedir((DIR*)dir);
}

// ##############################################################################################
// # Loading statistics                                                                         #
// #                                                                                            #
// # Opens and reads are timed for the loading profile in the log (hostLogLoadProfile,          #
// # debug.c): where the seconds before a level's first frame go.                               #
// ##############################################################################################
// Time spent opening and reading game files, for the loading profile (hostLogLoadProfile).
static unsigned long long sOpenTicks, sReadTicks, sReadBytes;
static unsigned long sOpenCount, sReadCount;

void hostFileStats(unsigned long* pOpens, unsigned long long* pOpenTicks, unsigned long* pReads, unsigned long long* pReadTicks,
                   unsigned long long* pReadBytes) {
    *pOpens = sOpenCount;
    *pOpenTicks = sOpenTicks;
    *pReads = sReadCount;
    *pReadTicks = sReadTicks;
    *pReadBytes = sReadBytes;
}

// ##############################################################################################
// # File cache pack                                                                            #
// #                                                                                            #
// # Opening a file on the SD card walks its folder, and ObjectData holds about 1800 files: an  #
// # open took about 157 ms on the console (642 opens, 101 of the 125 seconds before Good Egg's #
// # first frame, CIA 0.11.5). The PC converter (tools/3ds/convert_smg_files.py) writes every   #
// # game file up to 2 MB (archives and native models 4 MB) into sdmc:/smg/cache/pack.bin, and  #
// # lists every file of both trees in index.bin.                                               #
// #                                                                                            #
// # A listed path opens at its offset in the pack, or from the card for a larger file; a path  #
// # under those trees that is not listed does not exist, and fails with no folder walk.        #
// # Copying files into the pack on the console was tried and dropped: its SD writes ran at     #
// # about 45 KB/s, and the first boot took 11 minutes (CIA 0.11.7).                            #
// #                                                                                            #
// # The index is a hash table of the paths (case ignored, as FAT does). Reads from the pack    #
// # share one FILE, so each seek and read holds sPackLock: another thread cannot move the      #
// # position in between.                                                                       #
// ##############################################################################################
#define PACK_DIR "sdmc:/smg/cache"
#define PACK_PATH PACK_DIR "/pack.bin"
#define PACK_INDEX_PATH PACK_DIR "/index.bin"
#define PACK_MAGIC 0x324B5053u     // "SPK2"
#define PACK_UNPACKED 0xFFFFFFFFu  // offset of a listed file left on the card
#define PACK_SLOTS 16384           // hash table size (a power of two)

typedef struct {
    char* path;
    unsigned long offset, size;
} PackEntry;

typedef struct {
    FILE* file;            // a file of its own, or NULL for a packed one
    unsigned long offset;  // packed: where it starts in the pack
    unsigned long size;
} HostFile;

static PackEntry sPackEntries[PACK_SLOTS];
static unsigned long sPackCount;
static FILE* sPack;
static unsigned long sPackSize;
static bool sPackTried;
static LightLock sPackLock;

// FAT names ignore case, so lookups do too.
static unsigned long hashPath(const char* path) {
    unsigned long h = 2166136261u;
    for (; *path != '\0'; path++) {
        h = (h ^ (unsigned char)tolower((unsigned char)*path)) * 16777619u;
    }
    return h;
}

// The slot of path: its entry, or the empty slot it would take.
static PackEntry* findPackSlot(const char* path) {
    for (unsigned long i = hashPath(path) & (PACK_SLOTS - 1);; i = (i + 1) & (PACK_SLOTS - 1)) {
        PackEntry* e = &sPackEntries[i];
        if (e->path == NULL || strcasecmp(e->path, path) == 0) {
            return e;
        }
    }
}

// Paths the index lists completely.
static bool packCovers(const char* path) {
    return strncasecmp(path, "sdmc:/smg/files/", 16) == 0 || strncasecmp(path, "sdmc:/smg/native/", 17) == 0;
}

// Reads the whole index; with no pack, or an index that does not match it, files open from the card.
static void openPack(void) {
    sPackTried = true;
    LightLock_Init(&sPackLock);
    FILE* pack = WITH_PATH(fopen(PACK_PATH, "rb"));
    FILE* index = pack != NULL ? WITH_PATH(fopen(PACK_INDEX_PATH, "rb")) : NULL;
    if (index == NULL) {
        if (pack != NULL) {
            fclose(pack);
        }
        hostLog("file cache: none (run the PC converter to make %s)\n", PACK_DIR);
        return;
    }
    // Read in small pieces: with stdio's own 1 KB buffer the 430 KB took 430 reads of the card,
    // most of the 1.5 seconds the list took at every start (Old 3DS, CIA 0.25.46).
    setvbuf(index, NULL, _IOFBF, 64 * 1024);
    struct stat info;
    sPackSize = fstat(fileno(pack), &info) == 0 ? (unsigned long)info.st_size : 0;
    unsigned long magic = 0;
    bool ok = fread(&magic, 4, 1, index) == 1 && magic == PACK_MAGIC;
    unsigned long record[3];  // offset, size, path length
    char path[256];
    while (ok && fread(record, sizeof(record), 1, index) == 1) {
        ok = record[2] < sizeof(path) && fread(path, 1, record[2], index) == record[2] &&
             (record[0] == PACK_UNPACKED || record[0] + record[1] <= sPackSize) &&
             sPackCount < PACK_SLOTS * 3 / 4;
        if (ok) {
            path[record[2]] = '\0';
            PackEntry* e = findPackSlot(path);
            if (e->path == NULL) {
                e->path = strdup(path);
                sPackCount++;
            }
            e->offset = record[0];
            e->size = record[1];
        }
    }
    fclose(index);
    if (!ok) {
        for (unsigned long i = 0; i < PACK_SLOTS; i++) {
            free(sPackEntries[i].path);
            sPackEntries[i].path = NULL;
        }
        sPackCount = 0;
        fclose(pack);
        hostLog("file cache: %s does not match %s (run the PC converter again); files open from the card\n",
                PACK_INDEX_PATH, PACK_PATH);
        return;
    }
    // Large reads go straight to the SD card; a big buffer only slows them down.
    setvbuf(pack, NULL, _IONBF, 0);
    sPack = pack;
    hostLog("file cache: %lu files listed, pack %lu KB\n", sPackCount, sPackSize / 1024);
}

// The whole paths the index lists under the game files (FILES_ROOT), in an array the caller
// frees, with their count in pCount. NULL with no file cache: rvl/dvd.cpp then scans the card.
const char** hostFileCacheGamePaths(unsigned long* pCount) {
    if (!sPackTried) {
        openPack();
    }
    *pCount = 0;
    const char** paths = sPack != NULL ? malloc(sPackCount * sizeof(const char*)) : NULL;
    if (paths == NULL) {
        return NULL;
    }
    for (unsigned long i = 0; i < PACK_SLOTS; i++) {
        const char* path = sPackEntries[i].path;
        if (path != NULL && strncasecmp(path, FILES_ROOT "/", sizeof(FILES_ROOT)) == 0) {
            paths[(*pCount)++] = path;
        }
    }
    return paths;
}

// Without stdio's buffer each fread is one request to the card. Through that 1 KB buffer a large
// one was two, the last bytes on their own, and each request costs some milliseconds.
void* hostFileOpenUnbuffered(const char* path) {
    FILE* file = WITH_PATH(fopen(path, "rb"));
    if (file != NULL) {
        setvbuf(file, NULL, _IONBF, 0);
    }
    return file;
}

static FILE* openUnpacked(const char* path, unsigned long* pSize) {
    FILE* file = hostFileOpenUnbuffered(path);
    if (file != NULL) {
        struct stat info;
        *pSize = fstat(fileno(file), &info) == 0 ? (unsigned long)info.st_size : 0;
    }
    return file;
}

// ##############################################################################################
// # Opening and reading a game file                                                            #
// #                                                                                            #
// # A handle is either a packed file (an offset and size in the pack) or a file of its own on  #
// # the card. Reads past the end of a packed file are cut to its size, as fread would do for a #
// # real file. The SD card is read without stdio's buffer: the game's reads are large, and a   #
// # buffer only copies them twice.                                                             #
// ##############################################################################################
void* hostFileOpen(const char* path) {
    unsigned long long start = svcGetSystemTick();
    if (!sPackTried) {
        openPack();
    }
    HostFile* handle = NULL;
    FILE* file = NULL;
    unsigned long size = 0;
    const PackEntry* packed = sPack != NULL ? findPackSlot(path) : NULL;
    const bool listed = packed != NULL && packed->path != NULL;
    const bool inPack = listed && packed->offset != PACK_UNPACKED;
    if (!inPack && (packed == NULL || listed || !packCovers(path))) {
        file = openUnpacked(path, &size);
    }
    if (inPack || file != NULL) {
        handle = malloc(sizeof(HostFile));
    }
    if (handle != NULL) {
        handle->file = file;
        handle->offset = inPack ? packed->offset : 0;
        handle->size = inPack ? packed->size : size;
    } else if (file != NULL) {
        fclose(file);
    }
    sOpenTicks += svcGetSystemTick() - start;
    sOpenCount++;
    return handle;
}

long hostFileSize(void* file) {
    return (long)((HostFile*)file)->size;
}

// ##############################################################################################
// # Read-ahead                                                                                 #
// #                                                                                            #
// # Each request to the card costs some milliseconds whatever its size, and the game's files   #
// # are read in small pieces: a native model's header, tables and materials took about 7       #
// # reads, an archive's first 32 bytes one more (Old 3DS, CIA 0.25.44: 1999 reads of 15 KB on  #
// # average took 13.9 s). A read smaller than READ_AHEAD fetches READ_AHEAD bytes, never past  #
// # the end of its game file, and the reads that follow take theirs from memory. Larger reads  #
// # go straight to their destination.                                                          #
// #                                                                                            #
// # Only for a file that lies in the pack right after the last one read it goes on into the    #
// # next ones: the converter puts together the 48 galaxies' scenario archives, 1 KB each,      #
// # which every start reads one after the other.                                               #
// # One buffer for every file, used with sPackLock held.                                       #
// ##############################################################################################
#define READ_AHEAD (16 * 1024)
static unsigned char sAhead[READ_AHEAD];
static FILE* sAheadFile;
static unsigned long sAheadStart, sAheadEnd;  // the part of sAheadFile in the buffer
static unsigned long sLastFileEnd;            // of the last packed file read, in the pack
static bool sInOrder;                         // that file came right after the one before it

// size bytes of file from offset on. limit: where a read-ahead ends, at least offset + size.
static long readCard(FILE* file, unsigned char* dst, unsigned long size, unsigned long offset,
                     unsigned long limit) {
    unsigned long done = 0;
    while (done < size) {
        const unsigned long at = offset + done, left = size - done;
        if (file == sAheadFile && at >= sAheadStart && at < sAheadEnd) {
            const unsigned long ready = sAheadEnd - at < left ? sAheadEnd - at : left;
            memcpy(dst + done, sAhead + (at - sAheadStart), ready);
            done += ready;
            continue;
        }
        if (fseek(file, (long)at, SEEK_SET) != 0) {
            return done != 0 ? (long)done : -1;
        }
        const bool ahead = left < READ_AHEAD;
        const unsigned long rest = limit - at < READ_AHEAD ? limit - at : READ_AHEAD;
        const unsigned long want = ahead ? rest : left;
        const unsigned long got = fread(ahead ? sAhead : dst + done, 1, want, file);
        sReadCount++;
        sReadBytes += got;
        if (!ahead) {
            return (long)(done + got);
        }
        sAheadFile = file;
        sAheadStart = at;
        sAheadEnd = at + got;
        if (got == 0) {
            break;
        }
    }
    return (long)done;
}

// For the early reader below: it stays off the card while the game itself is reading.
static unsigned long sGameReads;           // going on now
static unsigned long long sLastGameRead;   // when the last one ended

long hostFileRead(void* file, void* pDst, unsigned long size, unsigned long offset) {
    unsigned long long start = svcGetSystemTick();
    __atomic_add_fetch(&sGameReads, 1, __ATOMIC_SEQ_CST);
    HostFile* f = (HostFile*)file;
    if (offset >= f->size) {
        size = 0;
    } else if (size > f->size - offset) {
        size = f->size - offset;
    }
    const unsigned long base = f->file != NULL ? 0 : f->offset;
    const unsigned long end = base + f->size;
    LightLock_Lock(&sPackLock);
    if (f->file == NULL && end != sLastFileEnd) {
        sInOrder = base == sLastFileEnd;
        sLastFileEnd = end;
    }
    long result = readCard(f->file != NULL ? f->file : sPack, (unsigned char*)pDst, size,
                           base + offset, f->file == NULL && sInOrder ? sPackSize : end);
    LightLock_Unlock(&sPackLock);
    sLastGameRead = svcGetSystemTick();
    __atomic_sub_fetch(&sGameReads, 1, __ATOMIC_SEQ_CST);
    sReadTicks += sLastGameRead - start;
    return result;
}

void hostFileClose(void* file) {
    HostFile* f = (HostFile*)file;
    if (f->file != NULL) {
        LightLock_Lock(&sPackLock);
        if (sAheadFile == f->file) {
            sAheadFile = NULL;  // a file opened later may get the same address
        }
        LightLock_Unlock(&sPackLock);
        fclose(f->file);
    }
    free(f);
}

// ##############################################################################################
// # Reading early                                                                              #
// #                                                                                            #
// # One file at a time, read on core 2 while the game keeps running (gx/native.cpp decides     #
// # which). It has its own handle on the pack, so the game never waits for sPackLock because   #
// # of it. It reads 32 KB at a time and lets the game's own reads go first, but never waits    #
// # longer than EARLY_WAIT_MS, or a long load would keep it from starting at all.              #
// # It only reads sPackEntries, which nothing changes after openPack.                          #
// ##############################################################################################
#define EARLY_PIECE (32 * 1024)
#define EARLY_WAIT_MS 20
#define EARLY_QUIET_MS 2  // after a read of the game: its next one comes right behind
enum { EARLY_FREE, EARLY_READING, EARLY_READ, EARLY_FAILED };
static void* sEarlyThread;
static bool sEarlyRefused;
static LightEvent sEarlyWake;
static volatile bool sEarlyQuit;
static int sEarlyState = EARLY_FREE;
static char sEarlyPath[384];
static unsigned char* sEarlyDst;
static unsigned long sEarlySize;
static FILE* sEarlyPack;

static void letGameRead(void) {
    const unsigned long long msTicks = SYSCLOCK_ARM11 / 1000, start = svcGetSystemTick();
    while (!sEarlyQuit && svcGetSystemTick() - start < EARLY_WAIT_MS * msTicks) {
        const unsigned long long last = sLastGameRead, now = svcGetSystemTick();
        if (__atomic_load_n(&sGameReads, __ATOMIC_SEQ_CST) == 0 && (now < last || now - last > EARLY_QUIET_MS * msTicks)) {
            return;
        }
        svcSleepThread(500000);
    }
}

static bool readEarly(void) {
    const PackEntry* e = findPackSlot(sEarlyPath);
    if (e->path == NULL) {
        return false;
    }
    FILE* file = NULL;
    unsigned long offset = 0;
    const bool inPack = e->offset != PACK_UNPACKED;
    if (inPack) {
        if (e->size != sEarlySize) {
            return false;
        }
        if (sEarlyPack == NULL) {
            sEarlyPack = hostFileOpenUnbuffered(PACK_PATH);
        }
        file = sEarlyPack;
        offset = e->offset;
    } else {
        file = hostFileOpenUnbuffered(sEarlyPath);
    }
    bool ok = file != NULL && fseek(file, (long)offset, SEEK_SET) == 0;
    for (unsigned long done = 0; ok && done < sEarlySize;) {
        const unsigned long left = sEarlySize - done;
        const unsigned long want = left < EARLY_PIECE ? left : EARLY_PIECE;
        letGameRead();
        ok = !sEarlyQuit && fread(sEarlyDst + done, 1, want, file) == want;
        done += want;
    }
    if (!inPack && file != NULL) {
        fclose(file);
    }
    return ok;
}

static void earlyReader(void* arg) {
    while (!sEarlyQuit) {
        LightEvent_Wait(&sEarlyWake);
        if (__atomic_load_n(&sEarlyState, __ATOMIC_ACQUIRE) == EARLY_READING) {
            const bool ok = readEarly();
            __atomic_store_n(&sEarlyState, ok ? EARLY_READ : EARLY_FAILED, __ATOMIC_RELEASE);
        }
    }
    if (sEarlyPack != NULL) {
        fclose(sEarlyPack);
        sEarlyPack = NULL;
    }
}

int hostEarlyReadStart(const char* path, void* dst, unsigned long size) {
    const size_t length = strnlen(path, sizeof(sEarlyPath));
    if (sEarlyRefused || sPack == NULL || length == sizeof(sEarlyPath) ||
        __atomic_load_n(&sEarlyState, __ATOMIC_ACQUIRE) != EARLY_FREE) {
        return 0;
    }
    if (sEarlyThread == NULL) {
        LightEvent_Init(&sEarlyWake, RESET_ONESHOT);
        sEarlyThread = hostEarlyReaderCreate(earlyReader, NULL, 0x4000);
        if (sEarlyThread == NULL) {
            sEarlyRefused = true;
            return 0;
        }
    }
    memcpy(sEarlyPath, path, length + 1);
    sEarlyDst = dst;
    sEarlySize = size;
    __atomic_store_n(&sEarlyState, EARLY_READING, __ATOMIC_RELEASE);
    LightEvent_Signal(&sEarlyWake);
    return 1;
}

int hostEarlyReadState(void) {
    const int state = __atomic_load_n(&sEarlyState, __ATOMIC_ACQUIRE);
    if (state == EARLY_FREE || state == EARLY_READING) {
        return state == EARLY_FREE ? 0 : 2;
    }
    __atomic_store_n(&sEarlyState, EARLY_FREE, __ATOMIC_RELEASE);
    return state == EARLY_READ ? 1 : -1;
}

void hostEarlyReadStop(void) {
    if (sEarlyThread != NULL) {
        sEarlyQuit = true;
        LightEvent_Signal(&sEarlyWake);
        hostThreadJoin(sEarlyThread);
        sEarlyThread = NULL;
        sEarlyRefused = true;
    }
}

// ##############################################################################################
// # Plain files on the SD card                                                                 #
// #                                                                                            #
// # The emulated Wii NAND (rvl/nand.cpp: the saves, in sdmc:/smg/nand) and the port's own      #
// # files (sdmc:/smg/port, rvl/port_data.cpp): opened, created, renamed and deleted like       #
// # normal files, creating the folders on the way.                                             #
// ##############################################################################################
// Creates every missing directory leading to path (not path itself).
static void makeParentDirs(const char* path) {
    char buf[256];
    strncpy(buf, path, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    for (char* p = strchr(buf, '/'); p != NULL; p = strchr(p + 1, '/')) {
        if (p == buf || p[-1] == ':') {
            continue;
        }
        *p = '\0';
        WITH_PATH(mkdir(buf, 0777));
        *p = '/';
    }
}

int hostPathType(const char* path) {
    struct stat info;
    if (WITH_PATH(stat(path, &info)) != 0) {
        return 0;
    }
    return S_ISDIR(info.st_mode) ? 2 : 1;
}

void* hostFileOpenMode(const char* path, int access) {
    static const char* const kModes[4] = {"rb", "rb", "r+b", "r+b"};
    return WITH_PATH(fopen(path, kModes[access & 3]));
}

long hostFileReadNext(void* file, void* pDst, unsigned long size) {
    return (long)fread(pDst, 1, size, (FILE*)file);
}

long hostFileWriteNext(void* file, const void* pSrc, unsigned long size) {
    return (long)fwrite(pSrc, 1, size, (FILE*)file);
}

long hostFileSizeMode(void* file) {
    struct stat info;
    fflush((FILE*)file);  // a written save counts its unflushed bytes
    return fstat(fileno((FILE*)file), &info) == 0 ? (long)info.st_size : -1;
}

int hostFileCloseMode(void* file, int written) {
    FILE* f = (FILE*)file;
    // What was written, on the card before the close: a full or missing card fails here.
    const int onCard = !written || (fflush(f) == 0 && fsync(fileno(f)) == 0);
    return fclose(f) == 0 && onCard ? 0 : -1;
}

int hostFileCreate(const char* path) {
    makeParentDirs(path);
    FILE* file = WITH_PATH(fopen(path, "wb"));
    if (file == NULL) {
        return -1;
    }
    fclose(file);
    return 0;
}

int hostDirCreate(const char* path) {
    makeParentDirs(path);
    return WITH_PATH(mkdir(path, 0777)) == 0 ? 0 : -1;
}

int hostFileDelete(const char* path) {
    return WITH_PATH(remove(path)) == 0 ? 0 : -1;
}

int hostFileRename(const char* from, const char* to) {
    makeParentDirs(to);
    WITH_PATH(remove(to));
    return WITH_PATH(rename(from, to)) == 0 ? 0 : -1;
}

// ##############################################################################################
// # Capture files                                                                              #
// #                                                                                            #
// # Debug captures of the GPU commands (gx/capture.cpp): written in order with a large buffer, #
// # since SD writes are slow.                                                                  #
// ##############################################################################################
void* hostCaptureOpen(const char* path) {
    FILE* file = WITH_PATH(fopen(path, "wb"));
    if (file != NULL) {
        setvbuf(file, NULL, _IOFBF, 256 * 1024);
    }
    return file;
}

void hostCaptureWrite(void* file, const void* pData, unsigned long size) {
    fwrite(pData, 1, size, (FILE*)file);
}

void hostCaptureClose(void* file) {
    fclose((FILE*)file);
}
