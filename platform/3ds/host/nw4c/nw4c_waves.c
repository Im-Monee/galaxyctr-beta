// Which waves a sound can play: read from its sequence before it plays, so the host loads only
// those (nw4c_io.c) instead of every wave of its banks.
//
// Ogu's banks are shared by many sounds: Mario's voices are one bank of 160 waves (1.3 MB),
// and one of the instrument banks has 327 waves (4.8 MB, more than the wave cache). A sound
// plays a few of them: SE_PV_JUMP_S picks one of Mario's jump voices.
//
// The sequence is followed from the sound's start like nw4c_seq.c reads it, but along every
// way it could go: both sides of an "if", every jump, call, loop and opened track. The state
// that decides a note's wave goes along: program, bank select and transpose. A value the
// sequence takes from a variable (a game port) or from a random range is followed for each
// value of the range, and an unknown one counts as "any": an unknown program means the waves
// are known only when the notes play (the host then loads each one as its note asks for it,
// nw4c_seq.c), an unknown transpose means every key of the program. Velocity is not followed
// (the velocity range and the game's ports change it): every velocity region of a note's key
// counts.
//
// Most sound effects are Ogu's translations of JAudio's own sequences, which take the program
// from the game's ports (SE_PV_JUMP_S: which of Mario's voices): their waves come note by note.

#include "nw4c.h"

#include <string.h>

#define WALK_STACK 4      // the player's STACK_DEPTH (nw4c_seq.c)
#define WALK_PENDING 512  // ways still to follow
#define WALK_SEEN 4096    // states already followed (from branch targets only), a power of 2
#define WALK_NOTES 1024   // different (bank, program, key) notes
#define WALK_COMMANDS 200000
#define RANDOM_SPREAD 64  // a random program, bank or transpose wider than this counts as unknown

#define UNKNOWN (-32768)
#define ANY_KEY 0xFF

typedef struct {
    uint32_t pos;
    int16_t program, bank, transpose;  // UNKNOWN when not known
    uint8_t sp;
    uint8_t loop[WALK_STACK];
    uint32_t stack[WALK_STACK];
} WalkState;

typedef struct {
    const uint8_t* data;
    uint32_t size;
    WalkState pending[WALK_PENDING];
    int pendingCount;
    uint64_t seen[WALK_SEEN];
    uint32_t notes[WALK_NOTES];  // bank << 24 | program << 8 | key
    int noteCount;
    uint8_t anyProgram[NW4C_SOUND_BANKS];
    int failed;
} Walk;

static Walk sWalk;  // used only by the loader thread (and the PC tools)

static uint32_t rd32(const uint8_t* p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

// ##############################################################################################
// # Ways to follow                                                                             #
// ##############################################################################################
static uint64_t stateHash(const WalkState* s) {
    uint64_t h = 1469598103934665603ULL;
    uint32_t words[4 + 2 * WALK_STACK];
    int n = 0;
    words[n++] = s->pos;
    words[n++] = (uint32_t)(uint16_t)s->program << 16 | (uint16_t)s->bank;
    words[n++] = (uint32_t)(uint16_t)s->transpose << 8 | s->sp;
    for (int i = 0; i < s->sp; i++) {
        words[n++] = s->stack[i];
        words[n++] = s->loop[i];
    }
    for (int i = 0; i < n; i++) {
        for (int b = 0; b < 4; b++) {
            h = (h ^ (words[i] >> (b * 8) & 0xFF)) * 1099511628211ULL;
        }
    }
    return h != 0 ? h : 1;
}

// 1 the first time this state is seen. A full table ends the walk (every wave then counts).
static int firstVisit(Walk* w, const WalkState* s) {
    uint64_t h = stateHash(s);
    for (uint32_t i = (uint32_t)h & (WALK_SEEN - 1), tries = 0; tries < WALK_SEEN; i = (i + 1) & (WALK_SEEN - 1), tries++) {
        if (w->seen[i] == h) {
            return 0;
        }
        if (w->seen[i] == 0) {
            w->seen[i] = h;
            return 1;
        }
    }
    w->failed = 1;
    return 0;
}

static void follow(Walk* w, const WalkState* s) {
    if (w->failed || !firstVisit(w, s)) {
        return;
    }
    if (w->pendingCount >= WALK_PENDING) {
        w->failed = 1;
        return;
    }
    w->pending[w->pendingCount++] = *s;
}

static void addNote(Walk* w, int bank, int program, int key) {
    if (program == UNKNOWN) {
        for (int b = 0; b < NW4C_SOUND_BANKS; b++) {
            if (bank == UNKNOWN || bank == b) {
                w->anyProgram[b] = 1;
            }
        }
        return;
    }
    for (int b = 0; b < NW4C_SOUND_BANKS; b++) {
        if (bank != UNKNOWN && bank != b) {
            continue;
        }
        uint32_t note = (uint32_t)b << 24 | (uint32_t)(program & 0xFFFF) << 8 | (uint32_t)key;
        int known = 0;
        for (int i = 0; i < w->noteCount && !known; i++) {
            known = w->notes[i] == note;
        }
        if (known) {
            continue;
        }
        if (w->noteCount >= WALK_NOTES) {
            w->failed = 1;
            return;
        }
        w->notes[w->noteCount++] = note;
    }
}

// ##############################################################################################
// # Reading the sequence as nw4c_seq.c's trackRun does                                         #
// ##############################################################################################
static int readByte(Walk* w, WalkState* s, uint8_t* out) {
    if (s->pos >= w->size) {
        return 0;
    }
    *out = w->data[s->pos++];
    return 1;
}

static uint32_t readBytes(Walk* w, WalkState* s, int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; i++) {
        uint8_t b = 0;
        readByte(w, s, &b);
        v = v << 8 | b;
    }
    return v;
}

static uint32_t readVarLen(Walk* w, WalkState* s) {
    uint32_t v = 0;
    for (int i = 0; i < 4; i++) {
        uint8_t b = 0;
        readByte(w, s, &b);
        v = v << 7 | (b & 0x7F);
        if (!(b & 0x80)) {
            break;
        }
    }
    return v;
}

enum { ARG_U8, ARG_S8, ARG_S16, ARG_VARLEN };

// A command's last argument. *lo and *hi: its range (a random prefix), UNKNOWN for a variable.
static void readArg(Walk* w, WalkState* s, int type, int prefix, int* lo, int* hi) {
    if (prefix == 0xA0 || prefix == 0xA4) {
        *lo = (int16_t)readBytes(w, s, 2);
        *hi = (int16_t)readBytes(w, s, 2);
        if (*hi < *lo) {
            int t = *lo;
            *lo = *hi;
            *hi = t;
        }
        return;
    }
    if (prefix == 0xA1 || prefix == 0xA5) {
        readBytes(w, s, 1);
        *lo = *hi = UNKNOWN;
        return;
    }
    int v;
    switch (type) {
    case ARG_U8:
        v = (int)readBytes(w, s, 1);
        break;
    case ARG_S8:
        v = (int8_t)readBytes(w, s, 1);
        break;
    case ARG_S16:
        v = (int16_t)readBytes(w, s, 2);
        break;
    default:
        v = (int)readVarLen(w, s);
        break;
    }
    *lo = *hi = v;
}

// Sets one of the state's values (program, bank or transpose) to each value of a range: the
// state goes on with the first, the others are followed later.
static void setValue(Walk* w, WalkState* s, int16_t* field, int lo, int hi, int mask) {
    if (lo == UNKNOWN || hi - lo > RANDOM_SPREAD) {
        *field = UNKNOWN;
        return;
    }
    for (int v = hi; v > lo; v--) {
        int16_t old = *field;
        *field = (int16_t)(mask != 0 ? v & mask : v);
        follow(w, s);
        *field = old;
    }
    *field = (int16_t)(mask != 0 ? lo & mask : lo);
}

static void newTrack(WalkState* s, uint32_t pos) {
    memset(s, 0, sizeof(*s));
    s->pos = pos;
}

// Follows one way until it ends (or joins a way already followed).
static void walkOne(Walk* w, WalkState s, uint32_t* budget) {
    for (;;) {
        if (w->failed || (*budget)-- == 0) {
            w->failed = 1;
            return;
        }
        uint8_t c;
        if (!readByte(w, &s, &c)) {
            return;
        }
        int prefix = 0, conditional = 0;
        while (c >= 0xA0 && c <= 0xA5) {
            if (c == 0xA2) {
                conditional = 1;
            } else {
                prefix = c;
            }
            if (!readByte(w, &s, &c)) {
                return;
            }
        }
        // A command under "if" may not run: the way without it is followed too.
        WalkState skipped;
        int lo, hi;

        if (c < 0x80) {
            readBytes(w, &s, 1);
            readArg(w, &s, ARG_VARLEN, prefix, &lo, &hi);
            int key;
            if (s.transpose == UNKNOWN) {
                key = ANY_KEY;
            } else {
                key = c + s.transpose;
                key = key < 0 ? 0 : key > 127 ? 127 : key;
            }
            addNote(w, s.bank, s.program, key);
            continue;
        }
        if (c == 0x80) {
            readArg(w, &s, ARG_VARLEN, prefix, &lo, &hi);
            continue;
        }
        if (c == 0x81) {
            readArg(w, &s, ARG_VARLEN, prefix, &lo, &hi);
            if (conditional) {
                follow(w, &s);
            }
            setValue(w, &s, &s.program, lo, hi, 0);
            continue;
        }
        if (c == 0x88) {
            readBytes(w, &s, 1);
            WalkState track;
            newTrack(&track, readBytes(w, &s, 3));
            follow(w, &track);
            continue;
        }
        if (c == 0x89 || c == 0x8A) {
            uint32_t offset = readBytes(w, &s, 3);
            if (conditional) {
                skipped = s;
                follow(w, &skipped);
            }
            if (c == 0x8A) {
                if (s.sp >= WALK_STACK) {
                    continue;
                }
                s.stack[s.sp] = s.pos;
                s.loop[s.sp] = 0;
                s.sp++;
            }
            s.pos = offset;
            follow(w, &s);
            return;
        }
        if (c == 0xD4) {
            readArg(w, &s, ARG_U8, prefix, &lo, &hi);
            if (conditional) {
                follow(w, &s);
            }
            if (s.sp < WALK_STACK) {
                s.stack[s.sp] = s.pos;
                s.loop[s.sp] = 1;
                s.sp++;
            }
            continue;
        }
        if (c >= 0xB0 && c <= 0xDF) {
            readArg(w, &s, c == 0xC3 || c == 0xC4 ? ARG_S8 : ARG_U8, prefix, &lo, &hi);
            if (c == 0xB6 || c == 0xC3) {
                if (conditional) {
                    follow(w, &s);
                }
                setValue(w, &s, c == 0xB6 ? &s.bank : &s.transpose, lo, hi, c == 0xB6 ? 3 : 0);
            }
            continue;
        }
        if (c == 0xE0 || c == 0xE1 || c == 0xE3 || c == 0xE4) {
            readArg(w, &s, ARG_S16, prefix, &lo, &hi);
            continue;
        }
        if (c == 0xF0) {
            int sub = (int)readBytes(w, &s, 1);
            if ((sub >= 0x80 && sub <= 0x8B) || (sub >= 0x90 && sub <= 0x95)) {
                readBytes(w, &s, 1);
                readArg(w, &s, ARG_S16, prefix, &lo, &hi);
            } else {
                readBytes(w, &s, 2);
            }
            continue;
        }
        if (c == 0xFC) {
            // A loop's end: back to its start (again) or on (the count ran out).
            if (s.sp > 0 && s.loop[s.sp - 1]) {
                WalkState again = s;
                again.pos = s.stack[s.sp - 1];
                follow(w, &again);
                s.sp--;
                follow(w, &s);
                return;
            }
            continue;
        }
        if (c == 0xFD) {
            if (conditional) {
                skipped = s;
                follow(w, &skipped);
            }
            while (s.sp > 0 && s.loop[s.sp - 1]) {
                s.sp--;
            }
            if (s.sp > 0) {
                s.pos = s.stack[--s.sp];
                follow(w, &s);
                return;
            }
            continue;
        }
        if (c == 0xFE) {
            readBytes(w, &s, 2);
            continue;
        }
        if (c == 0xFB) {
            continue;
        }
        if (c == 0xFF) {
            if (conditional) {
                continue;
            }
            return;
        }
        return;  // a command the player does not know ends its track there too
    }
}

// ##############################################################################################
// # The waves                                                                                  #
// ##############################################################################################
static int addWave(uint16_t* waves, int n, int max, uint16_t wave) {
    for (int i = 0; i < n; i++) {
        if (waves[i] == wave) {
            return n;
        }
    }
    if (n >= max) {
        return -1;
    }
    waves[n] = wave;
    return n + 1;
}

int nw4cSoundWaves(const uint8_t* cseq, uint32_t cseqSize, uint32_t start, const uint8_t* const bank[NW4C_SOUND_BANKS],
                   const uint32_t bankSize[NW4C_SOUND_BANKS], uint16_t* waves, int max, int* complete) {
    Walk* w = &sWalk;
    *complete = 0;
    memset(w, 0, sizeof(*w));
    // The DATA block, as nw4cPlayerStart finds it.
    uint32_t dataAt = cseq != NULL && cseqSize >= 0x30 && memcmp(cseq, "CSEQ", 4) == 0 ? rd32(cseq + 0x18) : 0xFFFFFFFF;
    if (dataAt == 0xFFFFFFFF || dataAt + 8 > cseqSize) {
        return -1;
    }
    w->data = cseq + dataAt + 8;
    w->size = rd32(cseq + dataAt + 4) - 8;
    if (w->size > cseqSize - dataAt - 8) {
        w->size = cseqSize - dataAt - 8;
    }

    WalkState first;
    newTrack(&first, start);
    follow(w, &first);
    uint32_t budget = WALK_COMMANDS;
    while (w->pendingCount > 0 && !w->failed) {
        WalkState s = w->pending[--w->pendingCount];
        walkOne(w, s, &budget);
    }
    if (w->failed) {
        return -1;
    }

    // A bank whose program is not known: its notes' waves are known only when they play.
    int n = 0;
    *complete = 1;
    for (int b = 0; b < NW4C_SOUND_BANKS; b++) {
        if (w->anyProgram[b] && bank[b] != NULL) {
            *complete = 0;
        }
    }
    for (int i = 0; i < w->noteCount && n >= 0; i++) {
        int b = (int)(w->notes[i] >> 24), program = (int)(w->notes[i] >> 8 & 0xFFFF), key = (int)(w->notes[i] & 0xFF);
        if (bank[b] == NULL || w->anyProgram[b]) {
            continue;
        }
        // Each region of the program's keys once (nw4c_bank.c), not each key and velocity.
        uint16_t found[256];
        int count = nw4cBankKeyWaves(bank[b], bankSize[b], program, key == ANY_KEY ? 0 : key, key == ANY_KEY ? 127 : key, found, 256);
        if (count < 0) {
            n = -1;
        }
        for (int f = 0; f < count && n >= 0; f++) {
            n = addWave(waves, n, max, found[f]);
        }
    }
    if (n < 0) {
        *complete = 0;
    }
    return n;
}
