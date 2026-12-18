// The NW4C archive's index: sounds by name, their sequences, banks and the waves.
//
// Galaxy.bcsar starts with three blocks (header at 0x14: type, offset, size each):
//   STRG (0x2000)  string table (and a search tree, not used): the names of all items
//   INFO (0x2001)  reference tables of sounds, banks, wave archives, players, groups, files
//   FILE (0x2002)  the archive's own files (sequences, banks, the wave archive)
// Only INFO and STRG are read here; the files are read by the host when a sound needs them.
// _workspace/tools/nw4c/bcsar_dump.py and cseq_scan.py dump the same structures.

#include "nw4c.h"

#include <stdlib.h>
#include <string.h>

static uint32_t rd16(const uint8_t* p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8;
}

static uint32_t rd32(const uint8_t* p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

uint32_t nw4cNameHash(const char* name) {
    uint32_t hash = 2166136261u;  // FNV-1a
    while (*name != '\0') {
        hash = (hash ^ (uint8_t)*name++) * 16777619u;
    }
    return hash;
}

static uint32_t hashBytes(const uint8_t* name, uint32_t size) {
    uint32_t hash = 2166136261u;
    for (uint32_t i = 0; i < size && name[i] != '\0'; i++) {
        hash = (hash ^ name[i]) * 16777619u;
    }
    return hash;
}

// ##############################################################################################
// # Reference tables                                                                           #
// #                                                                                            #
// # A table is a count and that many references (type u16, padding, offset s32), the offsets  #
// # counting from the table's start. Bounds are checked against the block, so a damaged       #
// # archive gives no sounds instead of a crash.                                                #
// ##############################################################################################
typedef struct {
    const uint8_t* base;
    uint32_t size;
} Block;

static int inBlock(const Block* b, uint32_t offset, uint32_t bytes) {
    return offset <= b->size && bytes <= b->size - offset;
}

// The table referenced by the INFO body's reference of this type, as an offset in INFO.
static int infoTable(const Block* info, uint32_t type, uint32_t* table) {
    for (uint32_t i = 0; i < 8 && inBlock(info, i * 8, 8); i++) {
        if (rd16(info->base + i * 8) == type) {
            *table = rd32(info->base + i * 8 + 4);
            return inBlock(info, *table, 4);
        }
    }
    return 0;
}

static uint32_t tableCount(const Block* b, uint32_t table) {
    uint32_t count = rd32(b->base + table);
    return inBlock(b, table + 4, count * 8) ? count : 0;
}

// The offset of entry i of a table, or 0 when it points outside the block.
static uint32_t tableEntry(const Block* b, uint32_t table, uint32_t i, uint32_t need) {
    int32_t offset = (int32_t)rd32(b->base + table + 4 + i * 8 + 4);
    uint32_t at = table + (uint32_t)offset;
    if (offset < 0 || !inBlock(b, at, need)) {
        return 0;
    }
    return at;
}

// The option values after a flags word: one u32 per set bit, in bit order. The value of bit
// `bit`, or `fallback` when it is not set.
static uint32_t optionValue(const Block* b, uint32_t flagsAt, int bit, uint32_t fallback) {
    uint32_t flags = rd32(b->base + flagsAt);
    if (!(flags & (1u << bit))) {
        return fallback;
    }
    uint32_t index = 0;
    for (int i = 0; i < bit; i++) {
        if (flags & (1u << i)) {
            index++;
        }
    }
    uint32_t at = flagsAt + 4 + index * 4;
    return inBlock(b, at, 4) ? rd32(b->base + at) : fallback;
}

// ##############################################################################################
// # Building the index                                                                         #
// #                                                                                            #
// # A sound entry: file ID (+0), player (+4), volume (+8), the detail reference (+0x0C: type   #
// # 0x2201 stream, 0x2202 wave sound, 0x2203 sequence), option flags (+0x14) with the name's   #
// # string ID (bit 0) and the player priority (bit 2). A sequence's detail: its bank table     #
// # (+0), the tracks it may open (+8), option flags (+0x0C) with the start offset (bit 0) and  #
// # the voice priority (bit 1). A file entry points to its location: offset in the FILE body   #
// # and size (0x220C), or a path (0x220D, the streams).                                        #
// ##############################################################################################
static const Nw4cArchive* sSortArchive;

static int compareHash(const void* a, const void* b) {
    uint32_t ha = sSortArchive->sounds[*(const uint16_t*)a].nameHash;
    uint32_t hb = sSortArchive->sounds[*(const uint16_t*)b].nameHash;
    return ha < hb ? -1 : ha > hb ? 1 : 0;
}

static void freeArchive(Nw4cArchive* a) {
    free(a->sounds);
    free(a->byHash);
    free(a->files);
    free(a->bankFile);
    free(a->waves);
    free(a->streams);
    memset(a, 0, sizeof(*a));
}

int nw4cArchiveBuild(Nw4cArchive* a, const uint8_t* infoData, uint32_t infoSize, const uint8_t* strgData, uint32_t strgSize,
                     uint32_t fileBody) {
    memset(a, 0, sizeof(*a));
    a->waveArchiveFile = NW4C_NONE;
    Block info = {infoData, infoSize}, strg = {strgData, strgSize};
    uint32_t soundTable, bankTable, waveArchiveTable, fileTable;
    if (!infoTable(&info, 0x2100, &soundTable) || !infoTable(&info, 0x2101, &bankTable) ||
        !infoTable(&info, 0x2103, &waveArchiveTable) || !infoTable(&info, 0x2106, &fileTable)) {
        return 0;
    }

    // The string table: count, then (type, offset, size) from the table's start.
    uint32_t strings = inBlock(&strg, 0, 8) ? rd32(strg.base + 4) : 0;
    uint32_t stringCount = inBlock(&strg, strings, 4) ? rd32(strg.base + strings) : 0;
    if (!inBlock(&strg, strings + 4, stringCount * 12)) {
        stringCount = 0;
    }

    a->soundCount = (int)tableCount(&info, soundTable);
    a->fileCount = (int)tableCount(&info, fileTable);
    a->bankCount = (int)tableCount(&info, bankTable);
    a->sounds = calloc((size_t)a->soundCount + 1, sizeof(Nw4cSound));
    a->byHash = calloc((size_t)a->soundCount + 1, sizeof(uint16_t));
    a->files = calloc((size_t)a->fileCount + 1, sizeof(Nw4cSpan));
    a->bankFile = calloc((size_t)a->bankCount + 1, sizeof(uint16_t));
    a->streams = calloc(128, sizeof(*a->streams));
    if (a->sounds == NULL || a->byHash == NULL || a->files == NULL || a->bankFile == NULL || a->streams == NULL) {
        freeArchive(a);
        return 0;
    }

    for (int i = 0; i < a->fileCount; i++) {
        uint32_t entry = tableEntry(&info, fileTable, (uint32_t)i, 8);
        if (entry == 0 || rd16(info.base + entry) != 0x220C) {
            continue;
        }
        uint32_t loc = entry + rd32(info.base + entry + 4);
        if (inBlock(&info, loc, 12)) {
            a->files[i].offset = fileBody + rd32(info.base + loc + 4);
            a->files[i].size = rd32(info.base + loc + 8);
        }
    }
    for (int i = 0; i < a->bankCount; i++) {
        uint32_t entry = tableEntry(&info, bankTable, (uint32_t)i, 4);
        a->bankFile[i] = entry != 0 ? (uint16_t)rd32(info.base + entry) : NW4C_NONE;
    }
    if (tableCount(&info, waveArchiveTable) > 0) {
        uint32_t entry = tableEntry(&info, waveArchiveTable, 0, 4);
        if (entry != 0) {
            a->waveArchiveFile = (uint16_t)rd32(info.base + entry);
        }
    }

    for (int i = 0; i < a->soundCount; i++) {
        Nw4cSound* s = &a->sounds[i];
        a->byHash[i] = (uint16_t)i;
        for (int b = 0; b < NW4C_SOUND_BANKS; b++) {
            s->bank[b] = NW4C_NONE;
        }
        s->file = NW4C_NONE;
        uint32_t entry = tableEntry(&info, soundTable, (uint32_t)i, 0x18);
        if (entry == 0) {
            continue;
        }
        const uint8_t* e = info.base + entry;
        uint32_t detailType = rd16(e + 0x0C);
        uint32_t detail = entry + rd32(e + 0x10);
        s->file = (uint16_t)rd32(e);
        s->volume = e[8];
        s->playerPriority = (uint8_t)optionValue(&info, entry + 0x14, 2, 64);
        uint32_t nameId = optionValue(&info, entry + 0x14, 0, 0xFFFFFFFF);
        if (nameId < stringCount) {
            const uint8_t* ref = strg.base + strings + 4 + nameId * 12;
            uint32_t at = strings + rd32(ref + 4), size = rd32(ref + 8);
            if (inBlock(&strg, at, size)) {
                s->nameHash = hashBytes(strg.base + at, size);
            }
        }

        if (detailType == 0x2203 && inBlock(&info, detail, 0x10)) {
            s->type = NW4C_SOUND_SEQ;
            s->allocTracks = (uint16_t)rd32(info.base + detail + 8);
            s->startOffset = optionValue(&info, detail + 0x0C, 0, 0);
            s->channelPriority = (uint8_t)optionValue(&info, detail + 0x0C, 1, 64);
            uint32_t banks = detail + rd32(info.base + detail + 4);
            uint32_t count = inBlock(&info, banks, 4) ? rd32(info.base + banks) : 0;
            for (uint32_t b = 0; b < count && b < NW4C_SOUND_BANKS && inBlock(&info, banks + 4 + b * 4, 4); b++) {
                uint32_t id = rd32(info.base + banks + 4 + b * 4);
                if (id >> 24 == 3 && (id & 0xFFFFFF) < (uint32_t)a->bankCount) {
                    s->bank[b] = (uint16_t)(id & 0xFFFFFF);
                }
            }
        } else if (detailType == 0x2201) {
            s->type = NW4C_SOUND_STREAM;
            uint32_t fileEntry = s->file < a->fileCount ? tableEntry(&info, fileTable, s->file, 8) : 0;
            if (fileEntry != 0 && rd16(info.base + fileEntry) == 0x220D && a->streamCount < 128) {
                uint32_t loc = fileEntry + rd32(info.base + fileEntry + 4);
                struct Nw4cStreamPath* p = &a->streams[a->streamCount];
                uint32_t n = 0;
                while (n + 1 < sizeof(p->path) && inBlock(&info, loc + n, 1) && info.base[loc + n] != '\0') {
                    p->path[n] = (char)info.base[loc + n];
                    n++;
                }
                p->sound = (uint16_t)i;
                a->streamCount++;
            }
        } else if (detailType == 0x2202) {
            s->type = NW4C_SOUND_WAVE;
        }
    }

    sSortArchive = a;
    qsort(a->byHash, (size_t)a->soundCount, sizeof(uint16_t), compareHash);
    sSortArchive = NULL;
    for (int i = 1; i < a->soundCount; i++) {
        if (a->sounds[a->byHash[i]].nameHash == a->sounds[a->byHash[i - 1]].nameHash && a->sounds[a->byHash[i]].nameHash != 0) {
            nw4cHostLog("nw4c: sounds %d and %d have the same name hash\n", a->byHash[i - 1], a->byHash[i]);
        }
    }
    return 1;
}

// ##############################################################################################
// # The wave archive                                                                           #
// #                                                                                            #
// # CWAR: header with the INFO (0x6800) and FILE (0x6801) blocks at 0x14 and 0x20. INFO holds  #
// # a count and, per wave, (type, padding, offset, size), the offset counting from the FILE    #
// # block's body.                                                                              #
// ##############################################################################################
int nw4cArchiveSetWaves(Nw4cArchive* a, const uint8_t* cwar, uint32_t size, uint32_t cwarOffset) {
    if (size < 0x2C || memcmp(cwar, "CWAR", 4) != 0) {
        return 0;
    }
    uint32_t infoAt = rd32(cwar + 0x18), fileAt = rd32(cwar + 0x24);
    if (infoAt + 12 > size) {
        return 0;
    }
    uint32_t count = rd32(cwar + infoAt + 8);
    if (infoAt + 12 + count * 12 > size) {
        return 0;
    }
    free(a->waves);
    a->waves = calloc(count + 1, sizeof(Nw4cSpan));
    if (a->waves == NULL) {
        a->waveCount = 0;
        return 0;
    }
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t* e = cwar + infoAt + 12 + i * 12;
        a->waves[i].offset = cwarOffset + fileAt + 8 + rd32(e + 4);
        a->waves[i].size = rd32(e + 8);
    }
    a->waveCount = (int)count;
    return 1;
}

// ##############################################################################################
// # Lookups                                                                                    #
// ##############################################################################################
int nw4cFindSound(const Nw4cArchive* a, const char* name) {
    uint32_t hash = nw4cNameHash(name);
    int lo = 0, hi = a->soundCount - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        uint32_t h = a->sounds[a->byHash[mid]].nameHash;
        if (h == hash) {
            return a->byHash[mid];
        }
        if (h < hash) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return -1;
}

const char* nw4cStreamPath(const Nw4cArchive* a, int sound) {
    for (int i = 0; i < a->streamCount; i++) {
        if (a->streams[i].sound == sound) {
            return a->streams[i].path;
        }
    }
    return NULL;
}
