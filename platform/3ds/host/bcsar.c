// The NW4C sound archive (sdmc:/smg/files/NW4C/Galaxy.bcsar): its index, for the whole engine.
//
// The archive names its sounds with the game's own JAudio names (SE_SY_COIN, STM_TITLE...), so
// the game's sound ID becomes a name (snd/nw4c_game.cpp, snd/JASAramStream.cpp) and the name an
// entry of the index (nw4c/nw4c_archive.c). The STRG and INFO blocks are read once, the first
// time the index is asked for, and freed after it is built. The wave archive's table (the
// CWAR's INFO block) is read the same way. The files themselves are read when a sound needs
// them (nw4c_io.c).
//
// Layout (_workspace/tools/nw4c/bcsar_dump.py): a header with the STRG, INFO and FILE blocks at
// 0x14 (type, offset, size each).

#include "host.h"
#include "nw4c/nw4c.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Nw4cArchive sArchive;
static int sTried, sReady;

static unsigned rd16(const unsigned char* p) {
    return (unsigned)(p[0] | p[1] << 8);
}

static unsigned long rd32(const unsigned char* p) {
    return (unsigned long)p[0] | (unsigned long)p[1] << 8 | (unsigned long)p[2] << 16 | (unsigned long)p[3] << 24;
}

static unsigned char* readBlock(FILE* file, unsigned long offset, unsigned long size) {
    unsigned char* data = malloc(size);
    if (data != NULL && (fseek(file, (long)offset, SEEK_SET) != 0 || fread(data, 1, size, file) != size)) {
        free(data);
        data = NULL;
    }
    return data;
}

void hostBcsarPath(char* pPath, unsigned long size) {
    snprintf(pPath, size, "%s/NW4C/Galaxy.bcsar", hostFilesRoot());
}

// Galaxy.jaudio beside the archive (tools/3ds/nw4c_audio.py): what JAudio's instruments have and
// a CBNK cannot hold, about 35 KB, kept for the whole run (nw4c_seq.c, nw4cSetExtras). Without
// it the sounds play without random pitch and volume and pitch tables.
static void loadExtras(void) {
    char path[160];
    snprintf(path, sizeof(path), "%s/NW4C/Galaxy.jaudio", hostFilesRoot());
    FILE* file = hostFileOpenUnbuffered(path);
    if (file == NULL) {
        hostLog("bcsar: %s missing, instruments without their JAudio extras\n", path);
        return;
    }
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    unsigned char* data = size > 0 ? readBlock(file, 0, (unsigned long)size) : NULL;
    fclose(file);
    if (data != NULL) {
        nw4cSetExtras(data, (uint32_t)size);
        hostLog("bcsar: %s, %ld bytes\n", path, size);
    }
}

// ##############################################################################################
// # Building the index                                                                         #
// ##############################################################################################
static void loadIndex(void) {
    char path[160];
    hostBcsarPath(path, sizeof(path));
    FILE* file = hostFileOpenUnbuffered(path);
    if (file == NULL) {
        hostLog("bcsar: %s missing, no NW4C audio\n", path);
        return;
    }
    unsigned char head[0x40];
    unsigned long strgOff = 0, strgSize = 0, infoOff = 0, infoSize = 0, fileOff = 0;
    if (fread(head, 1, sizeof(head), file) == sizeof(head) && memcmp(head, "CSAR", 4) == 0) {
        for (unsigned i = 0; i < rd16(head + 0x10) && i < 3; i++) {
            const unsigned char* ref = head + 0x14 + i * 12;
            if (rd16(ref) == 0x2000) {
                strgOff = rd32(ref + 4);
                strgSize = rd32(ref + 8);
            } else if (rd16(ref) == 0x2001) {
                infoOff = rd32(ref + 4);
                infoSize = rd32(ref + 8);
            } else if (rd16(ref) == 0x2002) {
                fileOff = rd32(ref + 4);
            }
        }
    }
    // The sounds' names are needed while they are indexed, so both blocks are in memory for a
    // moment (about 1.4 MB, at startup).
    unsigned char* info = infoSize > 8 ? readBlock(file, infoOff, infoSize) : NULL;
    unsigned char* strg = info != NULL && strgSize > 8 ? readBlock(file, strgOff, strgSize) : NULL;
    if (info == NULL || strg == NULL ||
        !nw4cArchiveBuild(&sArchive, info + 8, (uint32_t)(infoSize - 8), strg + 8, (uint32_t)(strgSize - 8), (uint32_t)(fileOff + 8))) {
        // What was asked and what was left: an Old 3DS failed here with the file whole (0.25.1).
        hostLog("bcsar: %s unreadable (index %lu KB, names %lu KB, read %d %d, %lu KB free)\n",
                path, infoSize / 1024, strgSize / 1024, info != NULL, strg != NULL,
                hostGetFreeMemory() / 1024);
        free(info);
        free(strg);
        fclose(file);
        return;
    }
    free(info);
    free(strg);

    // The wave archive's table: its header first, then as much as its INFO block needs.
    if (sArchive.waveArchiveFile < sArchive.fileCount && sArchive.files[sArchive.waveArchiveFile].size != 0) {
        const Nw4cSpan* w = &sArchive.files[sArchive.waveArchiveFile];
        unsigned char* cwar = readBlock(file, w->offset, 0x40);
        if (cwar != NULL && memcmp(cwar, "CWAR", 4) == 0) {
            unsigned long need = rd32(cwar + 0x18) + rd32(cwar + 0x1C);  // up to the INFO block's end
            free(cwar);
            cwar = need < w->size ? readBlock(file, w->offset, need) : NULL;
            if (cwar == NULL || !nw4cArchiveSetWaves(&sArchive, cwar, (uint32_t)need, w->offset)) {
                hostLog("bcsar: the wave archive's table is unreadable\n");
            }
        }
        free(cwar);
    }
    fclose(file);
    sReady = 1;
    loadExtras();
    int seqs = 0;
    for (int i = 0; i < sArchive.soundCount; i++) {
        seqs += sArchive.sounds[i].type == NW4C_SOUND_SEQ;
    }
    hostLog("bcsar: %d sounds (%d sequences, %d streams), %d banks, %d waves, %lu KB of index\n", sArchive.soundCount, seqs,
            sArchive.streamCount, sArchive.bankCount, sArchive.waveCount,
            (unsigned long)(sArchive.soundCount * (sizeof(Nw4cSound) + 2) + sArchive.fileCount * sizeof(Nw4cSpan) +
                            sArchive.waveCount * sizeof(Nw4cSpan) + sArchive.bankCount * 2 + 128 * sizeof(*sArchive.streams)) /
                1024);
}

const Nw4cArchive* hostNw4cArchive(void) {
    if (!sTried) {
        sTried = 1;
        loadIndex();
    }
    return sReady ? &sArchive : NULL;
}

int hostBcsarStreamPath(const char* name, char* pPath, unsigned long size) {
    const Nw4cArchive* archive = hostNw4cArchive();
    if (archive == NULL || name[0] == '\0') {
        return 0;
    }
    const char* file = nw4cStreamPath(archive, nw4cFindSound(archive, name));
    if (file == NULL) {
        return 0;
    }
    snprintf(pPath, size, "%s/NW4C/%s", hostFilesRoot(), file);
    return 1;
}

// The engine's log lines go to the port's log.
void nw4cHostLog(const char* format, ...) {
    char line[256];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    hostLog("%s", line);
}
