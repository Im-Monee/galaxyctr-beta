// Banks (CBNK) and waves (CWAV) of the NW4C archive.
//
// Ogu's archive has one bank per sound (BANK_<sound name>) and all waves in one wave archive.
// Checked on SE_SY_COIN's bank (audio_nw4c.md, "Fasi 2-3 in dettaglio").

#include "nw4c.h"

#include <string.h>

static uint32_t rd16(const uint8_t* p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8;
}

static uint32_t rd32(const uint8_t* p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

typedef struct {
    const uint8_t* base;
    uint32_t size;
} Block;

static int inBlock(const Block* b, uint32_t offset, uint32_t bytes) {
    return offset <= b->size && bytes <= b->size - offset;
}

// The target of the reference at `at` (offset from `from`), or 0 when outside the block.
static uint32_t follow(const Block* b, uint32_t from, uint32_t at, uint32_t need) {
    if (!inBlock(b, at, 8)) {
        return 0;
    }
    int32_t offset = (int32_t)rd32(b->base + at + 4);
    uint32_t target = from + (uint32_t)offset;
    return offset >= 0 && inBlock(b, target, need) ? target : 0;
}

// ##############################################################################################
// # The bank's INFO block                                                                      #
// #                                                                                            #
// # CBNK header: INFO (0x5800) referenced at 0x14. Its body (after the 8-byte block header)    #
// # holds two references: the wave ID table (type 0x0100: count, then the wave archive's item  #
// # ID and the wave's index) and the instrument table (0x0101: count and references, type      #
// # 0x5900 for an instrument).                                                                 #
// ##############################################################################################
static int bankInfo(const uint8_t* bank, uint32_t size, Block* body) {
    if (size < 0x20 || memcmp(bank, "CBNK", 4) != 0) {
        return 0;
    }
    uint32_t info = rd32(bank + 0x18);
    if (info + 0x18 > size) {
        return 0;
    }
    body->base = bank + info + 8;
    body->size = size - info - 8;
    return 1;
}

int nw4cBankWaves(const uint8_t* bank, uint32_t size, uint16_t* waves, int max) {
    Block b;
    if (!bankInfo(bank, size, &b)) {
        return 0;
    }
    uint32_t table = follow(&b, 0, 0, 4);
    if (table == 0) {
        return 0;
    }
    uint32_t count = rd32(b.base + table);
    int n = 0;
    for (uint32_t i = 0; i < count && n < max && inBlock(&b, table + 4 + i * 8, 8); i++) {
        waves[n++] = (uint16_t)rd32(b.base + table + 4 + i * 8 + 4);
    }
    return n;
}

// ##############################################################################################
// # Regions                                                                                    #
// #                                                                                            #
// # An instrument points to a key region table, a key region to a velocity region table. A     #
// # table is one of three kinds, named by the reference's type:                                #
// #   0x6000 direct: one reference                                                             #
// #   0x6001 ranges: count, the top value of each range (bytes, padded to 4), the references   #
// #   0x6002 index: lowest and highest value (bytes, 2 bytes padding), a reference per value   #
// # The references inside count from the table's start.                                       #
// ##############################################################################################
static uint32_t region(const Block* b, uint32_t owner, int value) {
    if (!inBlock(b, owner, 8)) {
        return 0;
    }
    uint32_t kind = rd16(b->base + owner);
    uint32_t table = follow(b, owner, owner, 4);
    if (table == 0) {
        return 0;
    }
    if (kind == 0x6000) {
        return follow(b, table, table, 8);
    }
    if (kind == 0x6001) {
        uint32_t count = rd32(b->base + table);
        uint32_t refs = table + 4 + ((count + 3) & ~3u);
        if (!inBlock(b, table + 4, count)) {
            return 0;
        }
        for (uint32_t i = 0; i < count; i++) {
            if (value <= b->base[table + 4 + i]) {
                return follow(b, table, refs + i * 8, 8);
            }
        }
        return 0;
    }
    if (kind == 0x6002) {
        int lo = b->base[table], hi = b->base[table + 1];
        if (value < lo || value > hi) {
            return 0;
        }
        return follow(b, table, table + 4 + (uint32_t)(value - lo) * 8, 8);
    }
    return 0;
}

// ##############################################################################################
// # Velocity regions                                                                           #
// #                                                                                            #
// # Index in the wave ID table (+0), flags (+4), then one u32 per set flag in bit order:      #
// #   bit 0 original key, bit 1 volume, bit 2 pan (pan, surround pan), bit 3 pitch (f32),      #
// #   bit 4 note options (ignore note-off, key group, interpolation), bit 9 the envelope: an   #
// #   offset from the region to a reference to attack, decay, sustain, hold, release (bytes).  #
// # Other flags carry values this engine does not use (sends, curves).                         #
// ##############################################################################################
static uint32_t regionValue(const Block* b, uint32_t vr, int bit, int* present) {
    uint32_t flags = rd32(b->base + vr + 4);
    *present = (flags >> bit) & 1;
    if (!*present) {
        return 0;
    }
    uint32_t index = 0;
    for (int i = 0; i < bit; i++) {
        index += (flags >> i) & 1;
    }
    uint32_t at = vr + 8 + index * 4;
    if (!inBlock(b, at, 4)) {
        *present = 0;
        return 0;
    }
    return rd32(b->base + at);
}

int nw4cBankNote(const uint8_t* bank, uint32_t size, int program, int key, int velocity, Nw4cNote* note) {
    Block b;
    if (!bankInfo(bank, size, &b)) {
        return 0;
    }
    uint32_t instruments = follow(&b, 0, 8, 4);
    if (instruments == 0 || program < 0 || (uint32_t)program >= rd32(b.base + instruments)) {
        return 0;
    }
    uint32_t ref = instruments + 4 + (uint32_t)program * 8;
    if (!inBlock(&b, ref, 8) || rd16(b.base + ref) != 0x5900) {
        return 0;
    }
    uint32_t instrument = follow(&b, instruments, ref, 8);
    uint32_t keyRegion = instrument != 0 ? region(&b, instrument, key) : 0;
    uint32_t vr = keyRegion != 0 ? region(&b, keyRegion, velocity) : 0;
    if (vr == 0 || !inBlock(&b, vr, 8)) {
        return 0;
    }

    uint32_t waveTable = follow(&b, 0, 0, 4);
    uint32_t waveIndex = rd32(b.base + vr);
    if (waveTable == 0 || waveIndex >= rd32(b.base + waveTable) || !inBlock(&b, waveTable + 4 + waveIndex * 8, 8)) {
        return 0;
    }
    note->wave = (uint16_t)rd32(b.base + waveTable + 4 + waveIndex * 8 + 4);

    int present;
    uint32_t v = regionValue(&b, vr, 0, &present);
    note->originalKey = present ? (uint8_t)v : 60;
    v = regionValue(&b, vr, 1, &present);
    note->volume = present ? (uint8_t)v : 127;
    v = regionValue(&b, vr, 2, &present);
    note->pan = present ? (uint8_t)v : 64;
    v = regionValue(&b, vr, 3, &present);
    if (present) {
        memcpy(&note->pitch, &v, sizeof(float));
    } else {
        note->pitch = 1.0f;
    }
    v = regionValue(&b, vr, 4, &present);
    note->ignoreNoteOff = present ? (uint8_t)(v & 0xFF) : 0;
    note->keyGroup = present ? (uint8_t)(v >> 8) : 0;
    note->attack = 127;
    note->decay = 127;
    note->sustain = 127;
    note->hold = 0;
    note->release = 127;
    v = regionValue(&b, vr, 9, &present);
    if (present) {
        uint32_t holder = vr + v;
        uint32_t adshr = follow(&b, holder, holder, 5);
        if (adshr != 0) {
            note->attack = b.base[adshr];
            note->decay = b.base[adshr + 1];
            note->sustain = b.base[adshr + 2];
            note->hold = b.base[adshr + 3];
            note->release = b.base[adshr + 4];
        }
    }
    return 1;
}

// ##############################################################################################
// # The waves of a program's keys, region by region                                            #
// #                                                                                            #
// # nw4cSoundWaves (nw4c_waves.c) asked nw4cBankNote for every velocity of every key a sound  #
// # plays: 128 calls per key, 16384 for a key not known, hundreds of milliseconds for a piece  #
// # of music on the loader thread. A table holds few regions, so each is read once here.       #
// ##############################################################################################
// The regions of the table at owner (region's kinds) whose values meet lo..hi, up to max.
static int regionsIn(const Block* b, uint32_t owner, int lo, int hi, uint32_t* out, int max) {
    if (!inBlock(b, owner, 8)) {
        return 0;
    }
    uint32_t kind = rd16(b->base + owner);
    uint32_t table = follow(b, owner, owner, 4);
    if (table == 0) {
        return 0;
    }
    int n = 0;
    if (kind == 0x6000) {
        uint32_t r = follow(b, table, table, 8);
        if (r != 0 && n < max) {
            out[n++] = r;
        }
    } else if (kind == 0x6001) {
        uint32_t count = rd32(b->base + table);
        uint32_t refs = table + 4 + ((count + 3) & ~3u);
        if (!inBlock(b, table + 4, count)) {
            return 0;
        }
        // Range i holds the values above the previous top up to its own top, as region reads it.
        int bottom = 0;
        for (uint32_t i = 0; i < count && n < max; i++) {
            int top = b->base[table + 4 + i];
            if (top >= bottom && top >= lo && bottom <= hi) {
                uint32_t r = follow(b, table, refs + i * 8, 8);
                if (r != 0) {
                    out[n++] = r;
                }
            }
            bottom = top + 1 > bottom ? top + 1 : bottom;
        }
    } else if (kind == 0x6002) {
        int first = b->base[table], last = b->base[table + 1];
        for (int v = lo > first ? lo : first; v <= (hi < last ? hi : last) && n < max; v++) {
            uint32_t r = follow(b, table, table + 4 + (uint32_t)(v - first) * 8, 8);
            if (r != 0) {
                out[n++] = r;
            }
        }
    }
    return n;
}

int nw4cBankKeyWaves(const uint8_t* bank, uint32_t size, int program, int keyLo, int keyHi, uint16_t* waves, int max) {
    Block b;
    if (!bankInfo(bank, size, &b)) {
        return 0;
    }
    uint32_t instruments = follow(&b, 0, 8, 4);
    if (instruments == 0 || program < 0 || (uint32_t)program >= rd32(b.base + instruments)) {
        return 0;
    }
    uint32_t ref = instruments + 4 + (uint32_t)program * 8;
    if (!inBlock(&b, ref, 8) || rd16(b.base + ref) != 0x5900) {
        return 0;
    }
    uint32_t instrument = follow(&b, instruments, ref, 8);
    uint32_t waveTable = follow(&b, 0, 0, 4);
    if (instrument == 0 || waveTable == 0) {
        return 0;
    }
    uint32_t keyRegions[128], velocityRegions[128];
    int keys = regionsIn(&b, instrument, keyLo, keyHi, keyRegions, 128), n = 0;
    for (int k = 0; k < keys; k++) {
        int velocities = regionsIn(&b, keyRegions[k], 0, 127, velocityRegions, 128);
        for (int v = 0; v < velocities; v++) {
            uint32_t vr = velocityRegions[v];
            if (!inBlock(&b, vr, 8)) {
                continue;
            }
            uint32_t waveIndex = rd32(b.base + vr);
            if (waveIndex >= rd32(b.base + waveTable) || !inBlock(&b, waveTable + 4 + waveIndex * 8, 8)) {
                continue;
            }
            if (n >= max) {
                return -1;
            }
            waves[n++] = (uint16_t)rd32(b.base + waveTable + 4 + waveIndex * 8 + 4);
        }
    }
    return n;
}

// ##############################################################################################
// # Waves                                                                                      #
// #                                                                                            #
// # CWAV header: INFO (0x7000) at 0x18, DATA (0x7001) at 0x24. INFO body: encoding, loop flag, #
// # sample rate (+4), loop start (+8), loop end and length (+0x0C), then the channel table     #
// # (+0x14). A channel: its samples (+4, from the DATA body) and its DSP-ADPCM information     #
// # (+0x0C, from the channel): 16 coefficients, then the start and loop contexts.              #
// ##############################################################################################
int nw4cWaveParse(const uint8_t* cwav, uint32_t size, Nw4cWave* w) {
    memset(w, 0, sizeof(*w));
    if (size < 0x28 || memcmp(cwav, "CWAV", 4) != 0) {
        return 0;
    }
    uint32_t info = rd32(cwav + 0x18) + 8, data = rd32(cwav + 0x24) + 8;
    if (info + 0x18 > size || data > size) {
        return 0;
    }
    const uint8_t* p = cwav + info;
    w->encoding = p[0];
    w->loop = p[1];
    w->rate = rd32(p + 4);
    w->loopStart = rd32(p + 8);
    w->loopEnd = rd32(p + 0x0C);
    uint32_t table = info + 0x14;
    uint32_t channels = rd32(cwav + table);
    if (channels == 0 || channels > 2 || table + 4 + channels * 8 > size) {
        return 0;
    }
    w->channels = (uint8_t)channels;
    for (uint32_t c = 0; c < channels; c++) {
        uint32_t ch = table + rd32(cwav + table + 4 + c * 8 + 4);
        if (ch + 0x10 > size) {
            return 0;
        }
        uint32_t samples = data + rd32(cwav + ch + 4);
        uint32_t adpcm = ch + rd32(cwav + ch + 0x0C);
        if (samples >= size || (w->encoding == NW4C_DSPADPCM && adpcm + 0x2E > size)) {
            return 0;
        }
        w->data[c] = cwav + samples;
        w->adpcm[c] = w->encoding == NW4C_DSPADPCM ? (const int16_t*)(cwav + adpcm) : NULL;
    }
    return 1;
}
