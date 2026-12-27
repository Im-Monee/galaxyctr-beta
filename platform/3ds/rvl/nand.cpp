// ##############################################################################################
// # The Wii's internal memory (NAND)                                                           #
// #                                                                                            #
// # Backed by a folder on the SD card. Absolute NAND paths map to sdmc:/smg/nand/<path>;       #
// # relative ones are relative to the game's home directory, as on the Wii. Save files keep    #
// # their Wii layout byte for byte. Calls complete immediately; the game makes them from its   #
// # own NAND thread. The builder never touches this folder: saves survive a new build.         #
// ##############################################################################################

#include "host.h"
#include "rvl_internal.h"
#include <revolution.h>
#include <revolution/nand.h>
#include <string.h>

static const char kRoot[] = "sdmc:/smg/nand";
static const char kHomeDir[] = "/title/00010000/524d4745/data";  // RMGE

static const u32 kPathSize = 160;

struct OpenFile {
    void* mFile;
    char mReplaces[kPathSize];  // opened for writing: the file it takes the place of
    bool mFailed;               // a write did not reach the card
};

static const int kMaxOpenFiles = 8;
static OpenFile sOpenFiles[kMaxOpenFiles];

// ##############################################################################################
// # Paths and open files                                                                       #
// #                                                                                            #
// # A NAND path into an SD path, and the NAND file info's handle (a few files are open at once #
// # at most).                                                                                  #
// #                                                                                            #
// # The game writes its save over the old one. Cut off halfway (an empty battery, the card     #
// # pulled out, a crash), the file would hold parts of both, and the game asks to delete such  #
// # a save. So what is opened for writing is a new file next to it, <name>.new, which takes    #
// # the old one's place in NANDClose, once all of it is on the card. The game always writes a  #
// # file whole. Taking its place is two steps, the old file removed and the new one renamed:   #
// # cut off between them, only the complete <name>.new is left, and pathType finishes the job. #
// ##############################################################################################
static void hostPath(const char* nandPath, char* out, u32 size) {
    if (nandPath[0] == '/') {
        snprintf(out, size, "%s%s", kRoot, nandPath);
    } else {
        snprintf(out, size, "%s%s/%s", kRoot, kHomeDir, nandPath);
    }
}

struct NewPath {
    explicit NewPath(const char* full) {
        snprintf(mPath, sizeof(mPath), "%s.new", full);
    }
    char mPath[kPathSize + 4];
};

// hostPathType of a NAND file, after finishing a replacement cut off between its two steps.
static int pathType(const char* full) {
    const int type = hostPathType(full);
    if (type != 0) {
        return type;
    }
    const NewPath written(full);
    if (hostPathType(written.mPath) != 1 || hostFileRename(written.mPath, full) != 0) {
        return 0;
    }
    hostLog("nand: %s was complete and takes its name\n", written.mPath);
    return 1;
}

static OpenFile* openFileOf(const NANDFileInfo* info) {
    const s32 fd = info->fileDescriptor;
    if (fd < 0 || fd >= kMaxOpenFiles || sOpenFiles[fd].mFile == nullptr) {
        return nullptr;
    }
    return &sOpenFiles[fd];
}

static void* fileOf(const NANDFileInfo* info) {
    const OpenFile* open = openFileOf(info);
    return open != nullptr ? open->mFile : nullptr;
}

s32 NANDCreate(const char* path, u8, u8) {
    char full[kPathSize];
    hostPath(path, full, sizeof(full));
    if (pathType(full) != 0) {
        return NAND_RESULT_EXISTS;
    }
    return hostFileCreate(full) == 0 ? NAND_RESULT_OK : NAND_RESULT_ACCESS;
}

s32 NANDOpen(const char* path, NANDFileInfo* info, u8 access) {
    char full[kPathSize];
    hostPath(path, full, sizeof(full));
    if (pathType(full) != 1) {
        return NAND_RESULT_NOEXISTS;
    }

    int fd = 0;
    while (fd < kMaxOpenFiles && sOpenFiles[fd].mFile != nullptr) {
        fd++;
    }
    if (fd == kMaxOpenFiles) {
        return NAND_RESULT_MAXFD;
    }

    OpenFile& open = sOpenFiles[fd];
    open.mReplaces[0] = '\0';
    open.mFailed = false;
    if (access == NAND_ACCESS_WRITE) {
        const NewPath written(full);
        if (hostFileCreate(written.mPath) != 0) {
            return NAND_RESULT_ACCESS;
        }
        open.mFile = hostFileOpenMode(written.mPath, access);
        strcpy(open.mReplaces, full);
    } else {
        open.mFile = hostFileOpenMode(full, access);
    }
    if (open.mFile == nullptr) {
        return NAND_RESULT_ACCESS;
    }
    info->fileDescriptor = fd;
    info->accType = access;
    strncpy(info->origPath, path, NAND_MAX_PATH - 1);
    info->origPath[NAND_MAX_PATH - 1] = '\0';
    return NAND_RESULT_OK;
}

s32 NANDClose(NANDFileInfo* info) {
    OpenFile* open = openFileOf(info);
    if (open == nullptr) {
        return NAND_RESULT_INVALID;
    }
    const bool writing = open->mReplaces[0] != '\0';
    const bool onCard = hostFileCloseMode(open->mFile, writing) == 0 && !open->mFailed;
    open->mFile = nullptr;
    info->fileDescriptor = -1;
    if (!writing) {
        return NAND_RESULT_OK;
    }
    const NewPath written(open->mReplaces);
    if (!onCard) {
        hostLog("nand: %s could not be written, the old file stays\n", open->mReplaces);
        hostFileDelete(written.mPath);
        return NAND_RESULT_ACCESS;
    }
    const bool renamed = hostFileRename(written.mPath, open->mReplaces) == 0;
    return renamed ? NAND_RESULT_OK : NAND_RESULT_ACCESS;
}

s32 NANDRead(NANDFileInfo* info, void* buf, u32 length) {
    void* file = fileOf(info);
    if (file == nullptr) {
        return NAND_RESULT_INVALID;
    }
    long read = hostFileReadNext(file, buf, length);
    return read < 0 ? NAND_RESULT_ACCESS : static_cast< s32 >(read);
}

s32 NANDWrite(NANDFileInfo* info, const void* buf, u32 length) {
    OpenFile* open = openFileOf(info);
    if (open == nullptr) {
        return NAND_RESULT_INVALID;
    }
    if (hostFileWriteNext(open->mFile, buf, length) != static_cast< long >(length)) {
        open->mFailed = true;
        return NAND_RESULT_ACCESS;
    }
    return static_cast< s32 >(length);
}

s32 NANDGetLength(NANDFileInfo* info, u32* length) {
    void* file = fileOf(info);
    if (file == nullptr) {
        return NAND_RESULT_INVALID;
    }
    long size = hostFileSizeMode(file);
    if (size < 0) {
        return NAND_RESULT_ACCESS;
    }
    *length = static_cast< u32 >(size);
    return NAND_RESULT_OK;
}

s32 NANDDelete(const char* path) {
    char full[kPathSize];
    hostPath(path, full, sizeof(full));
    if (pathType(full) == 0) {
        return NAND_RESULT_NOEXISTS;
    }
    // First what is left of a write cut off halfway: pathType would take it for a complete file.
    const NewPath written(full);
    if (hostPathType(written.mPath) == 1 && hostFileDelete(written.mPath) != 0) {
        return NAND_RESULT_ACCESS;
    }
    return hostFileDelete(full) == 0 ? NAND_RESULT_OK : NAND_RESULT_NOTEMPTY;
}

// Moves a file into another directory, keeping its name.
s32 NANDMove(const char* path, const char* destDir) {
    char from[kPathSize], dir[kPathSize], to[200];
    hostPath(path, from, sizeof(from));
    hostPath(destDir, dir, sizeof(dir));
    if (pathType(from) == 0) {
        return NAND_RESULT_NOEXISTS;
    }
    const char* name = strrchr(path, '/');
    name = name != nullptr ? name + 1 : path;
    snprintf(to, sizeof(to), "%s/%s", dir, name);
    return hostFileRename(from, to) == 0 ? NAND_RESULT_OK : NAND_RESULT_ACCESS;
}

// Free space check: the SD card always has room.
s32 NANDCheck(u32, u32, u32* answer) {
    *answer = 0;
    return NAND_RESULT_OK;
}

s32 NANDGetHomeDir(char path[NAND_MAX_PATH]) {
    strcpy(path, kHomeDir);
    return NAND_RESULT_OK;
}

// ##############################################################################################
// # Save banner                                                                                #
// #                                                                                            #
// # The banner the Wii shows for the save in its data management: filled as the SDK does,      #
// # though nothing on the 3DS shows it.                                                        #
// ##############################################################################################
static void copyBannerText(u16* dst, const u16* src) {
    for (int i = 0; i < NAND_BANNER_COMMENT_SIZE; i++) {
        dst[i] = src != nullptr ? src[i] : 0;
        if (dst[i] == 0) {
            break;
        }
    }
    dst[NAND_BANNER_COMMENT_SIZE - 1] = 0;
}

void NANDInitBanner(NANDBanner* banner, u32 flag, const u16* title, const u16* comment) {
    memset(banner, 0, 0x20 + sizeof(banner->comment));
    banner->signature = NAND_BANNER_SIGNATURE;
    banner->flag = flag;
    copyBannerText(banner->comment[0], title);
    copyBannerText(banner->comment[1], comment);
}
