// ##############################################################################################
// # The Wii disc file system (DVD)                                                             #
// #                                                                                            #
// # Backed by the converted game files on the SD card (sdmc:/smg/files, host/fs.c). At startup #
// # the folder is scanned into a table laid out like the disc's FST: entry 0 is the root and   #
// # each directory is followed by its contents, so entry numbers and directory iteration       #
// # behave like on the Wii. Names are compared without case, as on the disc.                   #
// #                                                                                            #
// # Reads are performed at once. Asynchronous reads report their completion through the I/O    #
// # interrupt, so their callbacks run from the interrupt dispatcher like on the Wii.           #
// ##############################################################################################

#include "host.h"
#include "rvl_internal.h"
#include <revolution.h>
#include <ctype.h>
#include <strings.h>

// Set to log every path the game looks for without finding it.
static const bool kLogMissingFiles = false;
// Set to log every path the game looks up.
static const bool kLogLookups = false;

// ##############################################################################################
// # The file table                                                                             #
// #                                                                                            #
// # One entry per file or directory, sorted by name inside each directory as on the disc; a    #
// # directory's entry holds the index after its last child, a file's its size (read when the   #
// # file is first opened).                                                                     #
// ##############################################################################################
struct FstEntry {
    char* mName;
    bool mIsDir;
    u32 mParent;
    // Directories: index of the first entry after their contents. Files: size, or -1 if unknown.
    s32 mNextOrSize;
};

static FstEntry* sEntries;
static u32 sEntryCount;
static u32 sEntryCapacity;
static u32 sCurrentDir;

static u32 addEntry(const char* pName, bool isDir, u32 parent) {
    if (sEntryCount == sEntryCapacity) {
        sEntryCapacity = sEntryCapacity == 0 ? 1024 : sEntryCapacity * 2;
        sEntries = static_cast< FstEntry* >(realloc(sEntries, sEntryCapacity * sizeof(FstEntry)));
    }

    FstEntry& entry = sEntries[sEntryCount];
    entry.mName = strdup(pName);
    entry.mIsDir = isDir;
    entry.mParent = parent;
    entry.mNextOrSize = -1;
    return sEntryCount++;
}

static int compareNames(const void* pA, const void* pB) {
    return strcasecmp(*static_cast< char* const* >(pA), *static_cast< char* const* >(pB));
}

static void buildPath(u32 entry, char* pDst, u32 size);

// Adds the contents of the directory at index dirIndex, recursively.
static void scanDirectory(u32 dirIndex) {
    char path[256];
    buildPath(dirIndex, path, sizeof(path));

    void* dir = hostDirOpen(path);
    if (dir == nullptr) {
        sEntries[dirIndex].mNextOrSize = sEntryCount;
        return;
    }

    // Collect names first, sorted, with a trailing marker for directories.
    char** names = nullptr;
    u32 count = 0;
    char name[128];
    int isDir;
    while (hostDirNext(dir, name, sizeof(name) - 1, &isDir)) {
        names = static_cast< char** >(realloc(names, (count + 1) * sizeof(char*)));
        size_t len = strlen(name);
        names[count] = static_cast< char* >(malloc(len + 2));
        memcpy(names[count], name, len);
        names[count][len] = isDir ? '/' : '\0';
        names[count][len + 1] = '\0';
        count++;
    }
    hostDirClose(dir);

    qsort(names, count, sizeof(char*), compareNames);

    for (u32 i = 0; i < count; i++) {
        size_t len = strlen(names[i]);
        bool entryIsDir = len > 0 && names[i][len - 1] == '/';
        if (entryIsDir) {
            names[i][len - 1] = '\0';
        }

        u32 index = addEntry(names[i], entryIsDir, dirIndex);
        if (entryIsDir) {
            scanDirectory(index);
        }

        free(names[i]);
    }

    free(names);
    sEntries[dirIndex].mNextOrSize = sEntryCount;
}

// ##############################################################################################
// # The table from the file cache's list                                                       #
// #                                                                                            #
// # The file cache's index (host/fs.c) lists every game file, and once it is there only the    #
// # files it lists open. Built from it, the table needs no folder reads: scanning the card's   #
// # 2522 entries took about 4.4 s at every start on an Old 3DS (CIA 0.25.44). The converter    #
// # and the builder write the index again whenever they change the files. Sorted whole and     #
// # without case, the paths come in the scan's order: a folder sorts as its name with a slash, #
// # its contents follow it. Without a file cache the card is scanned as before.                #
// ##############################################################################################
static int comparePaths(const void* pA, const void* pB) {
    return strcasecmp(*static_cast< const char* const* >(pA),
                      *static_cast< const char* const* >(pB));
}

// Drops every entry but the root, after a list that could not be used.
static void clearTable() {
    for (u32 i = 1; i < sEntryCount; i++) {
        free(sEntries[i].mName);
    }
    sEntryCount = 1;
}

static bool buildFromFileCache() {
    unsigned long count = 0;
    const char** paths = hostFileCacheGamePaths(&count);
    if (paths == nullptr || count == 0) {
        free(paths);
        return false;
    }
    qsort(paths, count, sizeof(paths[0]), comparePaths);

    static const int kMaxDepth = 16;
    // folders[0] is the root, folders[depth] the deepest folder still open.
    u32 folders[kMaxDepth + 1] = {0};
    int depth = 0;
    char name[128];
    const size_t rootLength = strlen(hostFilesRoot()) + 1;
    for (unsigned long i = 0; i < count; i++) {
        const char* rest = paths[i] + rootLength;
        // The open folders this path is still inside stay open, the others end here.
        int level = 0;
        while (level < depth) {
            const char* slash = strchr(rest, '/');
            const size_t length = slash != nullptr ? slash - rest : 0;
            const char* folder = sEntries[folders[level + 1]].mName;
            if (slash == nullptr || strncasecmp(folder, rest, length) != 0 ||
                folder[length] != '\0') {
                break;
            }
            rest = slash + 1;
            level++;
        }
        for (; depth > level; depth--) {
            sEntries[folders[depth]].mNextOrSize = sEntryCount;
        }
        // New folders on the way, then the file.
        for (const char* slash; (slash = strchr(rest, '/')) != nullptr; rest = slash + 1) {
            const size_t length = slash - rest;
            if (depth == kMaxDepth || length >= sizeof(name)) {
                free(paths);
                clearTable();
                return false;
            }
            memcpy(name, rest, length);
            name[length] = '\0';
            folders[depth + 1] = addEntry(name, true, folders[depth]);
            depth++;
        }
        addEntry(rest, false, folders[depth]);
    }
    for (; depth >= 0; depth--) {
        sEntries[folders[depth]].mNextOrSize = sEntryCount;
    }
    free(paths);
    return true;
}

static void buildPath(u32 entry, char* pDst, u32 size) {
    if (entry == 0) {
        snprintf(pDst, size, "%s", hostFilesRoot());
        return;
    }

    buildPath(sEntries[entry].mParent, pDst, size);
    size_t len = strlen(pDst);
    snprintf(pDst + len, size - len, "/%s", sEntries[entry].mName);
}

// ##############################################################################################
// # Finding a name in a folder                                                                 #
// #                                                                                            #
// # The game looks for each object's files under several names, most of which do not exist.    #
// # Each was compared with every name of its folder, about 1800 in ObjectData. The entries are #
// # in a hash table by folder and name now, without case as on the disc.                       #
// ##############################################################################################
static u16* sIndex;  // entry numbers, 0 in an empty slot (entry 0, the root, is in no folder)
static u32 sIndexMask;

// The slot of a name in a folder, or the empty one it would take.
static u16& indexSlot(u32 dir, const char* pName, size_t nameLen) {
    u32 hash = 2166136261u ^ dir;
    for (size_t i = 0; i < nameLen; i++) {
        hash = (hash ^ tolower(static_cast< u8 >(pName[i]))) * 16777619u;
    }
    for (;; hash++) {
        u16& slot = sIndex[hash & sIndexMask];
        const FstEntry& entry = sEntries[slot];
        if (slot == 0 ||
            (entry.mParent == dir && strncasecmp(entry.mName, pName, nameLen) == 0 &&
             entry.mName[nameLen] == '\0')) {
            return slot;
        }
    }
}

static void buildIndex() {
    u32 slots = 1024;
    while (slots < sEntryCount * 2) {
        slots *= 2;
    }
    sIndex = static_cast< u16* >(calloc(slots, sizeof(u16)));
    sIndexMask = slots - 1;
    if (sIndex == nullptr || sEntryCount > 0x10000) {
        hostFatal("Could not index the %lu game files.", sEntryCount);
    }
    for (u32 i = 1; i < sEntryCount; i++) {
        u16& slot = indexSlot(sEntries[i].mParent, sEntries[i].mName, strlen(sEntries[i].mName));
        if (slot == 0) {
            slot = static_cast< u16 >(i);
        }
    }
}

static s32 findChild(u32 dir, const char* pName, size_t nameLen) {
    const u16 entry = indexSlot(dir, pName, nameLen);
    return entry != 0 ? entry : -1;
}

// ##############################################################################################
// # Open files and reads                                                                       #
// #                                                                                            #
// # A few files stay open, the oldest closed first: an archive is read in many pieces, and     #
// # opening a file on the card is slow (the file cache pack, host/fs.c, makes most opens       #
// # cheap).                                                                                    #
// ##############################################################################################
// Open file handles, cached by entry number: the game reads archives in many pieces.
struct OpenFile {
    u32 mEntry;
    void* mHandle;
};

static const int kOpenFileCacheSize = 8;
static OpenFile sOpenFiles[kOpenFileCacheSize];
static int sNextOpenFile;

static void* getFileHandle(u32 entry) {
    for (int i = 0; i < kOpenFileCacheSize; i++) {
        if (sOpenFiles[i].mHandle != nullptr && sOpenFiles[i].mEntry == entry) {
            return sOpenFiles[i].mHandle;
        }
    }

    char path[256];
    buildPath(entry, path, sizeof(path));
    void* handle = hostFileOpen(path);
    if (handle == nullptr) {
        return nullptr;
    }

    OpenFile& slot = sOpenFiles[sNextOpenFile];
    sNextOpenFile = (sNextOpenFile + 1) % kOpenFileCacheSize;
    if (slot.mHandle != nullptr) {
        hostFileClose(slot.mHandle);
    }

    slot.mEntry = entry;
    slot.mHandle = handle;

    if (sEntries[entry].mNextOrSize < 0) {
        sEntries[entry].mNextOrSize = hostFileSize(handle);
    }

    return handle;
}

static s32 readFile(DVDFileInfo* pInfo, void* pDst, s32 length, s32 offset) {
    void* handle = getFileHandle(pInfo->startAddr);
    if (handle == nullptr) {
        return -1;
    }

    return hostFileRead(handle, pDst, length, offset);
}

// ##############################################################################################
// # Asynchronous completions                                                                   #
// #                                                                                            #
// # An asynchronous read is done at once and queued here; the I/O interrupt then runs its      #
// # callback, in order, as the Wii's drive interrupt would.                                    #
// ##############################################################################################
// Completed asynchronous commands, delivered by the I/O interrupt in order.
struct Completion {
    DVDCommandBlock* mBlock;
    s32 mResult;
    bool mIsFileInfo;
};

static const int kMaxCompletions = 64;
static Completion sCompletions[kMaxCompletions];
static int sCompletionHead;
static int sCompletionCount;

static void queueCompletion(DVDCommandBlock* pBlock, s32 result, bool isFileInfo) {
    if (sCompletionCount == kMaxCompletions) {
        hostFatal("Too many pending disc reads.");
    }

    Completion& completion = sCompletions[(sCompletionHead + sCompletionCount) % kMaxCompletions];
    completion.mBlock = pBlock;
    completion.mResult = result;
    completion.mIsFileInfo = isFileInfo;
    sCompletionCount++;
    hostInterruptRaise(HOST_IRQ_IO);
}

void rvlIOInterrupt() {
    while (sCompletionCount > 0) {
        Completion completion = sCompletions[sCompletionHead];
        sCompletionHead = (sCompletionHead + 1) % kMaxCompletions;
        sCompletionCount--;

        DVDCommandBlock* block = completion.mBlock;
        block->state = 0;

        if (completion.mIsFileInfo) {
            DVDFileInfo* info = reinterpret_cast< DVDFileInfo* >(block);
            if (info->callback != nullptr) {
                info->callback(completion.mResult, info);
            }
        } else if (block->callback != nullptr) {
            block->callback(completion.mResult, block);
        }
    }
}

extern "C" {

// ##############################################################################################
// # The DVD functions                                                                          #
// #                                                                                            #
// # Paths to entry numbers, opens and reads, directories. The drive is always ready: no cover, #
// # no disc errors.                                                                            #
// ##############################################################################################
void DVDInit(void) {
    if (sEntries != nullptr) {
        return;
    }

    u64 start = hostGetTick();
    addEntry("", true, 0);
    const bool listed = buildFromFileCache();
    if (!listed) {
        scanDirectory(0);
    }
    buildIndex();
    sCurrentDir = 0;

    u64 ms = (hostGetTick() - start) * 1000 / hostGetTickFrequency();
    hostLog("Disc: %lu entries in %s, %s (%lu ms)\n", sEntryCount, hostFilesRoot(),
            listed ? "from the file cache's list" : "scanned", static_cast< u32 >(ms));
    if (sEntryCount <= 1) {
        hostFatal("No game files found.\nCopy the game files to %s.", hostFilesRoot());
    }
}

// The path of a disc entry from the disc root ("/ObjectData/Mario.arc"); -1 for a bad entry.
static void buildRelPath(u32 entry, char* pDst, u32 size) {
    if (entry == 0) {
        pDst[0] = 0;
        return;
    }
    buildRelPath(sEntries[entry].mParent, pDst, size);
    size_t len = strlen(pDst);
    snprintf(pDst + len, size - len, "/%s", sEntries[entry].mName);
}

int rvlDVDEntryRelPath(s32 entry, char* pDst, u32 size) {
    if (entry <= 0 || static_cast< u32 >(entry) >= sEntryCount) {
        return -1;
    }
    buildRelPath(entry, pDst, size);
    return 0;
}

s32 DVDConvertPathToEntrynum(const char* pPath) {
    const char* pFullPath = pPath;
    if (kLogLookups) {
        hostLog("dvd: %s%c", pPath, 10);
    }
    u32 dir = *pPath == '/' ? 0 : sCurrentDir;

    while (*pPath != '\0') {
        while (*pPath == '/') {
            pPath++;
        }
        if (*pPath == '\0') {
            break;
        }

        const char* end = pPath;
        while (*end != '\0' && *end != '/') {
            end++;
        }

        size_t len = end - pPath;
        s32 next;
        if (len == 1 && pPath[0] == '.') {
            next = dir;
        } else if (len == 2 && pPath[0] == '.' && pPath[1] == '.') {
            next = sEntries[dir].mParent;
        } else {
            next = findChild(dir, pPath, len);
        }

        if (next < 0) {
            // The game probes for localized files first, so misses are normal.
            if (kLogMissingFiles) {
                hostLog("DVD: not found: %s (in \"%s\")\n", pFullPath, sEntries[dir].mName);
            }
            return -1;
        }

        dir = next;
        pPath = end;
    }

    return dir;
}

BOOL DVDFastOpen(s32 entry, DVDFileInfo* pInfo) {
    if (entry < 0 || static_cast< u32 >(entry) >= sEntryCount || sEntries[entry].mIsDir) {
        return FALSE;
    }

    if (getFileHandle(entry) == nullptr) {
        return FALSE;
    }

    pInfo->startAddr = entry;
    pInfo->length = sEntries[entry].mNextOrSize;
    pInfo->callback = nullptr;
    pInfo->cb.state = 0;
    pInfo->cb.next = pInfo->cb.prev = nullptr;
    return TRUE;
}

BOOL DVDOpen(const char* pPath, DVDFileInfo* pInfo) {
    s32 entry = DVDConvertPathToEntrynum(pPath);
    return entry >= 0 && DVDFastOpen(entry, pInfo);
}

BOOL DVDClose(DVDFileInfo* pInfo) {
    return TRUE;
}

s32 DVDReadPrio(DVDFileInfo* pInfo, void* pDst, s32 length, s32 offset, s32 prio) {
    return readFile(pInfo, pDst, length, offset);
}

BOOL DVDReadAsyncPrio(DVDFileInfo* pInfo, void* pDst, s32 length, s32 offset, DVDCallback callback, s32 prio) {
    pInfo->callback = callback;
    pInfo->cb.state = 1;
    queueCompletion(&pInfo->cb, readFile(pInfo, pDst, length, offset), true);
    return TRUE;
}

s32 DVDCancel(DVDCommandBlock* pBlock) {
    return 0;
}

s32 DVDGetCommandBlockStatus(const DVDCommandBlock* pBlock) {
    return pBlock->state;
}

// The "disc" is always present and idle.
s32 DVDGetDriveStatus(void) {
    return 0;
}

BOOL DVDCheckDiskAsync(DVDCommandBlock* pBlock, DVDCBCallback callback) {
    pBlock->callback = callback;
    pBlock->state = 1;
    queueCompletion(pBlock, 1, false);
    return TRUE;
}

BOOL DVDOpenDir(const char* pPath, DVDDir* pDir) {
    s32 entry = DVDConvertPathToEntrynum(pPath);
    if (entry < 0 || !sEntries[entry].mIsDir) {
        return FALSE;
    }

    pDir->entryNum = entry;
    pDir->location = entry + 1;
    pDir->next = sEntries[entry].mNextOrSize;
    return TRUE;
}

BOOL DVDReadDir(DVDDir* pDir, DVDDirEntry* pEntry) {
    u32 location = pDir->location;
    if (location <= pDir->entryNum || pDir->next <= location) {
        return FALSE;
    }

    pEntry->entryNum = location;
    pEntry->isDir = sEntries[location].mIsDir;
    pEntry->name = sEntries[location].mName;
    pDir->location = sEntries[location].mIsDir ? sEntries[location].mNextOrSize : location + 1;
    return TRUE;
}

BOOL DVDCloseDir(DVDDir* pDir) {
    return TRUE;
}

}  // extern "C"
