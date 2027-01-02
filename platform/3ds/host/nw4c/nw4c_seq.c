// The NW4C sequence player: Ogu's CSEQ sequences played on the host's voices.
//
// A player runs one sound: up to 16 tracks reading the sequence's commands, the sound's
// variables, and the voices its notes started. nw4cTick (every 2.5 ms of audio) advances the
// sequences by the tempo, then updates every voice: envelope, volume, pan, pitch, filter.
//
// The commands (CSEQ DATA block, offsets from its body):
//   0x00-0x7F note: key, velocity, length (variable-length)    0x80 wait, 0x81 program
//   0x88 open track (track, 24-bit offset)  0x89 jump  0x8A call  0xFD return  0xFF end
//   0xA0-0xA5 prefixes: random value, value from a variable, "if" (the next command runs only
//   when the last comparison was true), and timed versions (the time is skipped)
//   0xB0-0xDF one-byte parameters (timebase, bank, pan, volume, transpose, bend, priority,
//   note wait, tie, modulation, portamento, envelope, loop start, volume 2, filter, mute...)
//   0xE0 modulation delay, 0xE1 tempo, 0xE3 sweep pitch (16-bit)   0xFC loop end, 0xFE tracks
//   0xF0 0x80-0x8B variable arithmetic, 0xF0 0x90-0x95 comparisons
// Variables: 0-15 the sound's own (Ogu maps the game's ports 0-15 to them), 16-31 shared by
// all sounds, 32-47 the track's own. They start at -1.
//
// Volumes and envelopes follow the NintendoWare model: velocity squared, the envelope in
// decibels (attack as a multiplier per millisecond, decay and release in dB per millisecond,
// sustain as a squared level).

#include "nw4c.h"

#include <math.h>
#include <string.h>

static uint32_t rd32(const uint8_t* p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

// ##############################################################################################
// # State                                                                                      #
// ##############################################################################################
#define STACK_DEPTH 4
#define ENV_NONE 0xFF
#define VOLUME_MIN_DB -72.3f  // silence: the bottom of the DS sound system's level table
// JAudio's channel level (JASDriver::MAX_MIXERLEVEL, 0x2EE0 in 1.15) as its mixer adds a voice,
// at half that (dsp.cpp, mixChannel): a full voice in JAudio's mixer units.
#define JAUDIO_CHANNEL_LEVEL (0x2EE0 / 65536.0f)

typedef struct {
    uint32_t pos;
    uint8_t loop;   // 1: a loop entry, 0: a call
    uint8_t count;  // loops left (0: forever)
} StackEntry;

typedef struct {
    uint8_t active;
    uint32_t pos;
    int32_t wait;
    StackEntry stack[STACK_DEPTH];
    int sp;
    int16_t vars[16];  // variables 32-47
    uint8_t cmp;       // the last comparison
    uint8_t noteWait, tie, monophonic, mute, portaOn;
    uint8_t program, bankSelect, volume, volume2, mainVolume, pan, priority, bendRange, velocityRange, lpf;
    uint8_t fxSend;  // 0xD9, effect send A: JAudio's parameter 2 (fxmix) x 127
    uint8_t modDepth, modSpeed, modType, modRange, portaKey, portaTime;
    int8_t transpose, bend;
    int16_t modDelay, sweep;
    uint8_t env[5];  // attack, decay, sustain, hold, release overrides (ENV_NONE: the bank's)
    int tieVoice;    // the voice a tied note continues, or -1
    // The JAudio child track's mix.
    float extVolume, extPitch, extPan, extFxmix;
    uint8_t extMute, extFilter;
} Track;

typedef struct {
    volatile uint8_t used;
    uint16_t serial;  // part of the handle: a handle of an ended player matches no other
    uint8_t stopping, paused, muted, filter;
    uint8_t music;  // a JAISeq's sequence (the music), not a sound effect: see voiceAlloc
    int sound;
    const uint8_t* data;  // the sequence's DATA body
    uint32_t size;
    const uint8_t* bank[NW4C_SOUND_BANKS];
    uint32_t bankSize[NW4C_SOUND_BANKS];
    int priority;
    uint16_t tempo, timebase;
    float tickTime, tempoRate;
    float volume, pitch, pan, fxmix;  // JAudio's mix for the sound
    uint16_t open;             // bit n: track n was open after the last tick, or opened since
    int16_t vars[16];          // variables 0-15
    Track track[NW4C_TRACKS];
} Player;

enum { ENV_ATTACK, ENV_HOLD, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };

typedef struct {
    uint8_t used, player, track, key, released, phase, ignoreNoteOff;
    int priority;
    uint32_t serial;
    int32_t length;  // ticks until the note is released, -1 for none
    float db, attack, decay, sustainDb, release, hold, holdTime;
    float releaseEndDb;  // where JAudio's release table ends the note (voiceRelease)
    float volume;        // velocity squared times the region's volume
    float regionVolume;  // the region's volume (with its random draw), for tied notes' velocities
    float regionPan, regionPitch, rate;
    float sweep, sweepStep;  // semitones, and per tick
    float lfoPhase, lfoDelay;
    uint8_t channel, channels;  // stereo waves take one voice per channel
    uint16_t wave;              // held while the voice plays (nw4cHostHoldWave)
    // JAudio's instrument extras (Galaxy.jaudio, below): the entry, and the pitch table's state.
    const uint8_t* extras;
    uint8_t pitchRelease, pitchSegment;
    float pitchTable, pitchFrom, pitchTime;
    // A direct note's JAudio envelope (nw4cNoteOn, below): a linear attack and a direct release
    // in seconds (0: the bank's), the release's curve, the level it started from, the time in it.
    float linAttack, linRelease, linFrom, linTime;
    uint8_t linCurve;
    float heard;    // the volume of its last mix (voiceOutput), 0 to 1, for voiceRank
    uint8_t music;  // its player's music flag, for voiceAlloc
} Voice;

// The player number of a direct note's voices; their track number is the note's slot.
#define DIRECT_PLAYER 0xFF

// A note whose wave is not in memory yet: the host loads it (nw4cHostWantWave) and the note
// starts when it is there, a few milliseconds late. Its length counts down meanwhile; a note
// that would start more than PENDING_MS late, or has ended, is dropped.
#define PENDING_NOTES 16
#define PENDING_MS 150.0f

typedef struct {
    uint8_t used, player, track, key, velocity, portaKey;
    uint8_t noteOff;  // its track ended meanwhile: a note without a length ends as it starts
    uint16_t serial;  // the player's
    int32_t length;
    float ms;
    Nw4cNote note;
} PendingNote;

int nw4cTrace;
static const Nw4cArchive* sArchive;
static Player sPlayers[NW4C_PLAYERS];
static Voice sVoices[NW4C_VOICES_MAX];
static int16_t sGlobalVars[16];
static uint32_t sSerial, sRandom = 0x12345678;
static uint16_t sPlayerSerial;
static int sVoiceCount;
static PendingNote sPending[PENDING_NOTES];
static int sPendingAny;  // 0: surely none in use
static unsigned long sNotesWaited, sNotesLate;

static int random16(int lo, int hi) {
    sRandom = sRandom * 1664525u + 1013904223u;
    if (hi < lo) {
        int t = lo;
        lo = hi;
        hi = t;
    }
    return lo + (int)((sRandom >> 8) % (uint32_t)(hi - lo + 1));
}

// ##############################################################################################
// # Envelopes                                                                                  #
// #                                                                                            #
// # NintendoWare keeps the DS sound system's envelope, whose parameters (0-127) are rates per  #
// # 5 ms frame. The level is in decibels, from silence up to 0 dB:                            #
// #   attack   the level is multiplied by (255 - attack) / 256 every frame (above 108 by a     #
// #            table; 127: at once)                                                            #
// #   hold     0 dB for (hold+1)^2/4 ms                                                        #
// #   decay    down to the sustain level, and release down to silence, by a rate in 1/1280 dB  #
// #            per frame: 2r+1 below 50, 7680/(126-r) above, 15360 at 126, at once at 127      #
// #   sustain  a squared fraction of full scale                                                #
// # So release 117 (the coin) fades out in about half a second.                               #
// #                                                                                            #
// # The releases are JAudio's, fitted by tools/3ds/nw4c_audio.py (heard_release).              #
// # 1701 of Galaxy's 1761 instruments fall by JASOscillator's sCurveTableSampleCell, even in   #
// # decibels down to 40.8 dB below where the release began, then to nothing, and the release   #
// # table's stop ends the note. Ours went on down to VOLUME_MIN_DB, 1.8 times as long, so the  #
// # voices filled up far more often than on the Wii and notes still heard were taken (CIA      #
// # 0.25.15: SE_SY_ITEM_APPEAR broke up). A release now ends where JAudio's does.              #
// ##############################################################################################
#define ENV_FRAME_MS 5.0f
#define JAUDIO_RELEASE_END_DB 40.8f  // -20 log10(0.00915555), sCurveTableSampleCell's last step

static float attackFactor(int attack) {
    static const uint8_t table[19] = {0, 1, 5, 14, 26, 38, 51, 63, 73, 84, 92, 100, 109, 116, 123, 127, 132, 137, 143};
    if (attack < 0 || attack > 127) {
        attack = 127;
    }
    return (float)(attack < 109 ? 255 - attack : table[127 - attack]) / 256.0f;
}

// In dB per millisecond.
static float releaseRate(int release) {
    float units;
    if (release >= 127) {
        units = 65535.0f;
    } else if (release == 126) {
        units = 15360.0f;
    } else if (release < 50) {
        units = (float)((release << 1) + 1);
    } else {
        units = 7680.0f / (float)(126 - release);
    }
    return units / 1280.0f / ENV_FRAME_MS;
}

static float squareDb(int level) {
    if (level <= 0) {
        return VOLUME_MIN_DB;
    }
    if (level >= 127) {
        return 0.0f;
    }
    float db = 40.0f * log10f((float)level / 127.0f);
    return db < VOLUME_MIN_DB ? VOLUME_MIN_DB : db;
}

static float amplitudeDb(float amplitude) {
    float db = amplitude > 0.0f ? 20.0f * log10f(amplitude) : VOLUME_MIN_DB;
    return db < VOLUME_MIN_DB ? VOLUME_MIN_DB : db > 0.0f ? 0.0f : db;
}

static float curveWeight(int curve, float position);

static void envelopeUpdate(Voice* v, float ms) {
    // A direct note's JAudio envelope (JASOscillator: a linear level, not decibels).
    if (v->phase == ENV_RELEASE && v->linRelease > 0.0f) {
        v->linTime += ms / 1000.0f;
        float position = 16.0f * v->linTime / v->linRelease;
        v->db = position >= 16.0f ? VOLUME_MIN_DB : amplitudeDb(v->linFrom * curveWeight(v->linCurve, position));
        return;
    }
    if (v->phase == ENV_ATTACK && v->linAttack > 0.0f) {
        v->linTime += ms / 1000.0f;
        if (v->linTime >= v->linAttack) {
            v->db = 0.0f;
            v->phase = ENV_SUSTAIN;  // the ME envelope stays at full level until the release
        } else {
            v->db = amplitudeDb(v->linTime / v->linAttack);
        }
        return;
    }
    switch (v->phase) {
    case ENV_ATTACK:
        if (v->attack <= 0.0f) {
            v->db = 0.0f;
        } else {
            v->db *= powf(v->attack, ms / ENV_FRAME_MS);
        }
        if (v->db > -1.0f / 32.0f) {
            v->db = 0.0f;
            v->phase = ENV_HOLD;
            v->holdTime = 0.0f;
        }
        break;
    case ENV_HOLD:
        v->holdTime += ms;
        if (v->holdTime >= v->hold) {
            v->phase = ENV_DECAY;
        }
        break;
    case ENV_DECAY:
        v->db -= v->decay * ms;
        if (v->db <= v->sustainDb) {
            v->db = v->sustainDb;
            v->phase = ENV_SUSTAIN;
        }
        break;
    case ENV_SUSTAIN:
        break;
    case ENV_RELEASE:
        v->db -= v->release * ms;
        if (v->db <= v->releaseEndDb) {
            v->db = VOLUME_MIN_DB;  // the voice is freed at its next mix
        }
        break;
    }
}

// ##############################################################################################
// # Voices                                                                                     #
// #                                                                                            #
// # A note takes a free voice, or the least important busy one: notes no one hears that end    #
// # on their own first, then released notes (the oldest, whatever their sound), then the       #
// # lowest priority, then the oldest. A note never takes an audible voice of higher priority.  #
// #                                                                                            #
// # A sound effect never takes a sounding note of the music (a JAISeq's sequence) either:     #
// # with 64 voices the Wii's music keeps all its notes however busy the scene, and with 15 a  #
// # busy scene took the music's notes and the music went thin and quiet (owner, CIA 0.25.11). #
// # It may take the tail of a released one: a star's fanfare fills every voice, mostly with   #
// # tails, and Mario's voice found none and was missing (tests/audio/voice_test.c).           #
// # The music takes voices by the rules above, from the effects as from itself. The counts    #
// # of notes that took a busy voice and of notes that found none, for music and effects, go   #
// # to the log (nw4cVoiceStats, host/nw4c_io.c).                                              #
// #                                                                                            #
// # The Wii has 64 voices, the 3DS 15 to 22 (voice.c), so a sound far away or on a muted track #
// # (volume under VOICE_SILENT at its last mix) must not keep a voice that an audible sound   #
// # needs. Held notes (no length) are kept even when silent: a looping sound far away comes   #
// # back as the player walks closer, and a stolen held note would stay silent.                #
// ##############################################################################################
#define VOICE_SILENT 0.001f  // -60 dB of full scale, below the 16-bit output's hearing

// For a new note of the music (music != 0) or of an effect.
static int voiceRank(const Voice* v, int music) {
    if (v->heard < VOICE_SILENT && (v->released || v->length >= 0)) {
        return v->priority - 0x20000;
    }
    // A released note ranks the same whatever its sound, as on the Wii, where JASChannel::release
    // gives the DSP channel the track's release priority (0 unless a sequence sets it) and
    // JASDSPChannel::getLowestChannel takes the oldest: a quiet sound's fresh tails no longer go
    // before a loud one's old tails (SE_SY_ITEM_APPEAR broke up in the galaxies).
    // For an effect, the music's tails go after the effects' own and before any sounding note.
    if (v->released) {
        return !music && v->music ? -0x8000 : -0x10000;
    }
    return v->priority;
}

static void voiceFree(int i) {
    if (sVoices[i].used) {
        nw4cEchoStop(i);
        nw4cHostVoiceStop(i);
        nw4cHostHoldWave(sVoices[i].wave, 0);
        sVoices[i].used = 0;
    }
}

static unsigned long sStolen[2], sRefused[2];  // [0] effects, [1] music
// Who held the voices the last time all were busy, for the log: silent, held (no length, not
// released), released, music, and how many times all were busy.
static unsigned long sFull[5];

static void voiceFullLocked(void) {
    unsigned long silent = 0, held = 0, released = 0, music = 0;
    for (int i = 0; i < sVoiceCount; i++) {
        const Voice* v = &sVoices[i];
        silent += v->heard < VOICE_SILENT;
        held += !v->released && v->length < 0;
        released += v->released != 0;
        music += v->music != 0;
    }
    sFull[0] = silent, sFull[1] = held, sFull[2] = released, sFull[3] = music;
    sFull[4]++;
}

static int voiceAlloc(int priority, int music) {
    int best = -1;
    for (int i = 0; i < sVoiceCount; i++) {
        if (!nw4cHostVoiceAvailable(i)) {
            continue;  // lent by the music, which has it back (host/voice.c): nothing to take
        }
        if (!sVoices[i].used) {
            return i;
        }
        Voice* v = &sVoices[i];
        int p = voiceRank(v, music);
        if (!music && v->music && !v->released && p > v->priority - 0x20000) {
            continue;  // an effect leaves the music's audible notes alone
        }
        if (best < 0) {
            best = i;
            continue;
        }
        Voice* b = &sVoices[best];
        int pb = voiceRank(b, music);
        if (p < pb || (p == pb && v->serial < b->serial)) {
            best = i;
        }
    }
    if (best >= 0) {
        voiceFullLocked();
        int pb = voiceRank(&sVoices[best], music);
        if (pb <= priority) {
            sStolen[sVoices[best].music]++;
            voiceFree(best);
            return best;
        }
    }
    sRefused[music != 0]++;
    return -1;
}

// ##############################################################################################
// # JAudio's instrument extras (Galaxy.jaudio, written by tools/3ds/nw4c_audio.py)             #
// #                                                                                            #
// # What a JAudio instrument has and a CBNK cannot hold, per bank, program and wave:           #
// #   the random ranges (JASInstRand): at note on, pitch and volume times 1 + range x a       #
// #     random -1..1 (the bases are already in the bank);                                     #
// #   a pitch table (a pitch oscillator, JASChannel::effectOsc): segments of (curve, seconds,  #
// #     ratio) from the note on, then from the release; the voice's rate is times its value. #
// # A segment goes from the value before it to its ratio along one of JASOscillator's curves  #
// # (linear, square, square root, sample cell, 16 steps), as JASOscillator::update does.      #
// # Entries: 16 bytes (bank, program, wave: u16; attack and release counts: u8; pitch and     #
// # volume range: f32), then 4 attack and 4 release segments (curve u8, 3 padding, seconds    #
// # f32, ratio f32), sorted by bank, program, wave. Little-endian.                             #
// ##############################################################################################
#define EXTRAS_ENTRY 112
#define EXTRAS_SEGMENTS 4

static const uint8_t* sExtras;
static uint32_t sExtrasCount;
static uint32_t sInstRandom = 0x2545F491;

// -1..1, for the random ranges (the sequences' own random commands keep random16).
static float instRandom(void) {
    sInstRandom = sInstRandom * 1664525u + 1013904223u;
    return (float)(sInstRandom >> 8) / 8388608.0f - 1.0f;
}

// JASOscillator::sCurveTableLinear, sCurveTableSquare, sCurveTableSqRoot, sCurveTableSampleCell.
static const float kCurves[4][17] = {
    {1.0f, 0.9375f, 0.875f, 0.8125f, 0.75f, 0.6875f, 0.625f, 0.5625f, 0.5f, 0.4375f, 0.375f, 0.3125f, 0.25f, 0.1875f, 0.125f,
     0.0625f, 0.0f},
    {1.0f, 0.96824598f, 0.93541402f, 0.90138799f, 0.86602497f, 0.82915598f, 0.79056901f, 0.75f, 0.70710701f, 0.66143799f,
     0.61237198f, 0.55901700f, 0.5f, 0.43301299f, 0.35355300f, 0.25f, 0.0f},
    {1.0f, 0.87890601f, 0.765625f, 0.66015601f, 0.5625f, 0.47265601f, 0.390625f, 0.31640601f, 0.25f, 0.19140600f, 0.140625f,
     0.09765620f, 0.0625f, 0.03515620f, 0.015625f, 0.00390625f, 0.0f},
    {1.0f, 0.97048903f, 0.78127402f, 0.54628098f, 0.39979199f, 0.28931499f, 0.21210399f, 0.15747599f, 0.11261300f,
     0.08178960f, 0.05798520f, 0.04364150f, 0.03082370f, 0.02371290f, 0.01525930f, 0.00915555f, 0.0f},
};

// A curve's value at position 0-16 (JASOscillator::updateCurrentValue): 1 at the start, 0 at the end.
static float curveWeight(int curve, float position) {
    int i = (int)position;
    i = i < 0 ? 0 : i > 15 ? 15 : i;
    const float* c = kCurves[curve & 3];
    return c[i] + (c[i + 1] - c[i]) * (position - (float)i);
}

static uint32_t le16(const uint8_t* p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8;
}

static float lef32(const uint8_t* p) {
    uint32_t u = (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
    float f;
    memcpy(&f, &u, sizeof(f));
    return f;
}

static void setExtrasLocked(const uint8_t* data, uint32_t size) {
    sExtras = NULL;
    sExtrasCount = 0;
    if (data == NULL || size < 12 || memcmp(data, "GJIX", 4) != 0 || le16(data + 4) != 1) {
        return;
    }
    uint32_t count = le16(data + 8) | le16(data + 10) << 16;
    if (12 + (uint64_t)count * EXTRAS_ENTRY > size) {
        return;
    }
    sExtras = data + 12;
    sExtrasCount = count;
}

static const uint8_t* extrasFind(int bank, int program, int wave) {
    uint64_t key = (uint64_t)(bank & 0xFFFF) << 32 | (uint64_t)(program & 0xFFFF) << 16 | (uint64_t)(wave & 0xFFFF);
    uint32_t lo = 0, hi = sExtrasCount;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        const uint8_t* e = sExtras + mid * EXTRAS_ENTRY;
        uint64_t at = (uint64_t)le16(e) << 32 | (uint64_t)le16(e + 2) << 16 | le16(e + 4);
        if (at == key) {
            return e;
        }
        if (at < key) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return NULL;
}

// The voice's pitch table: the segment it is in, the value it started from, the time in it.
static void pitchTableStep(Voice* v, float seconds) {
    const uint8_t* e = v->extras;
    if (e == NULL) {
        return;
    }
    int count = v->pitchRelease ? e[7] : e[6];
    const uint8_t* table = e + 16 + (v->pitchRelease ? EXTRAS_SEGMENTS * 12 : 0);
    v->pitchTime += seconds;
    while (v->pitchSegment < count) {
        const uint8_t* s = table + v->pitchSegment * 12;
        float length = lef32(s + 4), target = lef32(s + 8);
        if (v->pitchTime < length) {
            float weight = curveWeight(s[0], 16.0f * v->pitchTime / length);
            v->pitchTable = v->pitchFrom * weight + target * (1.0f - weight);
            return;
        }
        v->pitchTime -= length;
        v->pitchFrom = target;
        v->pitchTable = target;
        v->pitchSegment++;
    }
}

static void voiceRelease(Voice* v) {
    if (!v->released) {
        v->released = 1;
        v->phase = ENV_RELEASE;
        v->releaseEndDb = v->db - JAUDIO_RELEASE_END_DB;
        if (v->extras != NULL && v->extras[7] != 0) {
            v->pitchRelease = 1;  // the release table, from the value reached
            v->pitchSegment = 0;
            v->pitchFrom = v->pitchTable;
            v->pitchTime = 0.0f;
        }
    }
}

// The end of a note: regions marked "ignore note-off" (percussion) play their wave to the end.
static void voiceNoteOff(Voice* v) {
    if (!v->ignoreNoteOff) {
        voiceRelease(v);
    }
}

// Drops the notes still waiting for their wave (track -1: the player's every track).
static void pendingDrop(int player, int track) {
    for (int i = 0; i < PENDING_NOTES; i++) {
        PendingNote* n = &sPending[i];
        if (n->used && n->player == player && (track < 0 || n->track == track)) {
            n->used = 0;
        }
    }
}

static void releaseTrackVoices(int player, int track, int immediately) {
    pendingDrop(player, track);
    for (int i = 0; i < sVoiceCount; i++) {
        Voice* v = &sVoices[i];
        if (v->used && v->player == player && (track < 0 || v->track == track)) {
            if (immediately) {
                voiceFree(i);
            } else {
                voiceRelease(v);
            }
        }
    }
}

// ##############################################################################################
// # Variables                                                                                  #
// ##############################################################################################
static int16_t* variable(Player* p, Track* t, int index) {
    if (index < 16) {
        return &p->vars[index];
    }
    if (index < 32) {
        return &sGlobalVars[index - 16];
    }
    if (index < 48) {
        return &t->vars[index - 32];
    }
    return NULL;
}

static int readVariable(Player* p, Track* t, int index) {
    int16_t* v = variable(p, t, index);
    return v != NULL ? *v : 0;
}

// ##############################################################################################
// # Tracks                                                                                     #
// ##############################################################################################
static void trackReset(Track* t, uint32_t pos) {
    memset(t, 0, sizeof(*t));
    t->active = 1;
    t->pos = pos;
    t->noteWait = 1;
    t->volume = 127;
    t->volume2 = 127;
    t->mainVolume = 127;
    t->pan = 64;
    t->priority = 64;
    t->bendRange = 2;
    t->velocityRange = 127;
    t->lpf = NW4C_FILTER_OFF;
    t->modSpeed = 16;
    t->modRange = 1;
    t->portaKey = 60;
    memset(t->env, ENV_NONE, sizeof(t->env));
    for (int i = 0; i < 16; i++) {
        t->vars[i] = -1;
    }
    t->tieVoice = -1;
    t->extVolume = 1.0f;
    t->extPitch = 1.0f;
    t->extPan = 0.5f;
    t->extFxmix = 0.0f;
    t->extFilter = NW4C_FILTER_OFF;
}

static int readByte(Player* p, Track* t, uint8_t* out) {
    if (t->pos >= p->size) {
        t->active = 0;
        return 0;
    }
    *out = p->data[t->pos++];
    return 1;
}

static uint32_t readBytes(Player* p, Track* t, int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; i++) {
        uint8_t b = 0;
        readByte(p, t, &b);
        v = v << 8 | b;
    }
    return v;
}

static uint32_t readVarLen(Player* p, Track* t) {
    uint32_t v = 0;
    for (int i = 0; i < 4; i++) {
        uint8_t b = 0;
        readByte(p, t, &b);
        v = v << 7 | (b & 0x7F);
        if (!(b & 0x80)) {
            break;
        }
    }
    return v;
}

enum { ARG_U8, ARG_S8, ARG_S16, ARG_VARLEN };

// A command's last argument: from the sequence, or from the prefix (random, variable).
static int readArg(Player* p, Track* t, int type, int prefix) {
    if (prefix == 0xA0 || prefix == 0xA4) {
        int lo = (int16_t)readBytes(p, t, 2), hi = (int16_t)readBytes(p, t, 2);
        return random16(lo, hi);
    }
    if (prefix == 0xA1 || prefix == 0xA5) {
        return readVariable(p, t, (int)readBytes(p, t, 1));
    }
    switch (type) {
    case ARG_U8:
        return (int)readBytes(p, t, 1);
    case ARG_S8:
        return (int8_t)readBytes(p, t, 1);
    case ARG_S16:
        return (int16_t)readBytes(p, t, 2);
    default:
        return (int)readVarLen(p, t);
    }
}

static uint8_t clampU7(int v) {
    return (uint8_t)(v < 0 ? 0 : v > 127 ? 127 : v);
}

// ##############################################################################################
// # Notes                                                                                      #
// ##############################################################################################
// A note's pitch sweep, as NintendoWare sets it at each note, a tied one included: from the
// sweep pitch (0xE3, 64 steps a semitone) plus, with portamento on, the distance from the
// porta key, back to the note over its length in ticks (over the porta time when portamento is
// on). A tied note takes the sweep it is written with, so JAudio's glides between tied notes
// (SE_SM_TALK_BUTTON_APPEAR: 71 rising to 86) are heard.
static void setSweep(Voice* v, const Track* t, int key, int length) {
    v->sweep = 0.0f;
    v->sweepStep = 0.0f;
    if (t->sweep != 0 && length > 0) {
        v->sweep = (float)t->sweep / 64.0f;
        v->sweepStep = v->sweep / (float)length;
    }
    if (t->portaOn) {
        v->sweep += (float)(t->portaKey - key);
        float ticks = t->portaTime > 0 ? (float)t->portaTime : 1.0f;
        v->sweepStep = v->sweep / ticks;
    }
}

// Starts a note's voices. 0 when its wave is not in memory yet.
static int noteStart(int pi, int ti, int key, int velocity, int length, const Nw4cNote* pnote) {
    Player* p = &sPlayers[pi];
    Track* t = &p->track[ti];
    Nw4cNote note = *pnote;
    uint32_t waveSize;
    const uint8_t* cwav = nw4cHostWave(note.wave, &waveSize);
    Nw4cWave wave;
    if (cwav == NULL || !nw4cWaveParse(cwav, waveSize, &wave)) {
        return 0;
    }

    int priority = p->priority * 128 + t->priority;
    // JAudio's extras for this instrument (Galaxy.jaudio): one random draw per note, as
    // JASInstRand::effect makes at note on, from a generator of its own.
    int bankSelect = t->bankSelect < NW4C_SOUND_BANKS ? t->bankSelect : 0;
    uint16_t bankIndex = sArchive->sounds[p->sound].bank[bankSelect];
    const uint8_t* extras = bankIndex != NW4C_NONE ? extrasFind(bankIndex, t->program, note.wave) : NULL;
    float pitchRandom = 1.0f, volumeRandom = 1.0f;
    if (extras != NULL) {
        pitchRandom += lef32(extras + 8) * instRandom();
        volumeRandom += lef32(extras + 12) * instRandom();
    }
    for (int c = 0; c < wave.channels; c++) {
        int vi = voiceAlloc(priority, p->music);
        if (vi < 0) {
            return 1;
        }
        Voice* v = &sVoices[vi];
        memset(v, 0, sizeof(*v));
        v->heard = 1.0f;  // not mixed yet: counts as heard until voiceOutput says otherwise
        v->used = 1;
        v->player = (uint8_t)pi;
        v->music = p->music;
        v->track = (uint8_t)ti;
        v->key = (uint8_t)key;
        v->priority = priority;
        v->serial = ++sSerial;
        v->length = length > 0 ? length : -1;
        v->ignoreNoteOff = note.ignoreNoteOff;
        v->channel = (uint8_t)c;
        v->channels = wave.channels;
        float vel = (float)velocity / 127.0f;
        // The region's volume is linear, 0-255 with 127 = 1.0 (Ogu's banks go above 127).
        v->regionVolume = (float)note.volume / 127.0f * volumeRandom;
        v->volume = vel * vel * v->regionVolume;
        v->regionPan = ((float)note.pan - 64.0f) / 63.0f;
        if (wave.channels == 2) {
            v->regionPan = c == 0 ? -1.0f : 1.0f;
        }
        v->regionPitch = note.pitch * powf(2.0f, (float)(key - note.originalKey) / 12.0f);
        v->rate = (float)wave.rate;
        v->regionPitch *= pitchRandom;
        v->extras = extras;
        v->pitchTable = 1.0f;
        v->pitchFrom = 1.0f;
        pitchTableStep(v, 0.0f);  // a table's first segment of no length sets its start
        int a = t->env[0] != ENV_NONE ? t->env[0] : note.attack;
        int d = t->env[1] != ENV_NONE ? t->env[1] : note.decay;
        int s = t->env[2] != ENV_NONE ? t->env[2] : note.sustain;
        int h = t->env[3] != ENV_NONE ? t->env[3] : note.hold;
        int r = t->env[4] != ENV_NONE ? t->env[4] : note.release;
        v->attack = attackFactor(a);
        // An instant attack starts at full level, so a note released in its first tick sounds.
        v->db = v->attack <= 0.0f ? 0.0f : VOLUME_MIN_DB;
        v->phase = v->attack <= 0.0f ? ENV_HOLD : ENV_ATTACK;
        v->decay = releaseRate(d);
        v->sustainDb = squareDb(s);
        v->hold = (float)((h + 1) * (h + 1)) / 4.0f;
        if (h == 0) {
            v->hold = 0.0f;
        }
        v->release = releaseRate(r);
        setSweep(v, t, key, length);
        v->lfoDelay = (float)t->modDelay * 5.0f;
        nw4cHostVoiceStart(vi, &wave, c);
        nw4cEchoStart(vi, &wave, c);
        v->wave = note.wave;
        nw4cHostHoldWave(note.wave, 1);
        if (c == 0) {
            t->tieVoice = vi;
        }
    }
    return 1;
}

static void notePend(int pi, int ti, int key, int velocity, int length, const Nw4cNote* note) {
    nw4cHostWantWave(note->wave);
    for (int i = 0; i < PENDING_NOTES; i++) {
        PendingNote* n = &sPending[i];
        if (!n->used) {
            n->used = 1;
            sPendingAny = 1;
            n->player = (uint8_t)pi;
            n->track = (uint8_t)ti;
            n->key = (uint8_t)key;
            n->velocity = (uint8_t)velocity;
            n->portaKey = sPlayers[pi].track[ti].portaKey;
            n->serial = sPlayers[pi].serial;
            n->length = length > 0 ? length : -1;
            n->ms = 0.0f;
            n->noteOff = 0;
            n->note = *note;
            sNotesWaited++;
            return;
        }
    }
    sNotesLate++;
}

// Every sub-frame: the waiting notes whose wave has come start, the others age.
static void pendingUpdate(void) {
    if (!sPendingAny) {
        return;
    }
    sPendingAny = 0;
    for (int i = 0; i < PENDING_NOTES; i++) {
        PendingNote* n = &sPending[i];
        if (!n->used) {
            continue;
        }
        Player* p = &sPlayers[n->player];
        Track* t = &p->track[n->track];
        if (!p->used || p->serial != n->serial || p->stopping) {
            n->used = 0;
            continue;
        }
        if (p->paused) {
            sPendingAny = 1;
            continue;
        }
        // As if it had started on time: the portamento from the key before it.
        uint8_t portaKey = t->portaKey;
        t->portaKey = n->portaKey;
        uint32_t serial = sSerial;
        int started = noteStart(n->player, n->track, n->key, n->velocity, n->length, &n->note);
        t->portaKey = portaKey;
        if (started) {
            n->used = 0;
            for (int v = 0; v < sVoiceCount && n->noteOff; v++) {
                if (sVoices[v].used && sVoices[v].serial > serial) {
                    voiceNoteOff(&sVoices[v]);
                }
            }
        } else if ((n->ms += NW4C_TICK_SECONDS * 1000.0f) > PENDING_MS) {
            n->used = 0;
            sNotesLate++;
        } else {
            sPendingAny = 1;
        }
    }
}

static void pendingStatsLocked(unsigned long* waited, unsigned long* late) {
    *waited = sNotesWaited;
    *late = sNotesLate;
}

static void voiceStatsLocked(unsigned long stolen[2], unsigned long refused[2], unsigned long full[5]) {
    for (int k = 0; k < 2; k++) {
        stolen[k] = sStolen[k];
        refused[k] = sRefused[k];
    }
    for (int k = 0; k < 5; k++) {
        full[k] = sFull[k];
    }
}

static void noteOn(int pi, int ti, int key, int velocity, int length) {
    Player* p = &sPlayers[pi];
    Track* t = &p->track[ti];
    key += t->transpose;
    key = key < 0 ? 0 : key > 127 ? 127 : key;
    velocity = velocity * t->velocityRange / 127;
    if (t->mute || t->extMute || p->stopping) {
        return;
    }

    // A tied note keeps its voice and changes pitch, velocity and length, with its own sweep (as
    // JAudio and NintendoWare continue a note: the region stays, the velocity is the new note's;
    // a chain of tied notes fading in velocity, as SE_SY_CTRL_GUIDE_CHANGE's echo, kept its first
    // note's level until 7 Dec 2026).
    if (t->tie && t->tieVoice >= 0 && sVoices[t->tieVoice].used && sVoices[t->tieVoice].player == pi &&
        sVoices[t->tieVoice].track == ti && !sVoices[t->tieVoice].released) {
        Voice* v = &sVoices[t->tieVoice];
        float vel = (float)velocity / 127.0f;
        v->volume = vel * vel * v->regionVolume;
        v->regionPitch *= powf(2.0f, (float)(key - v->key) / 12.0f);
        v->key = (uint8_t)key;
        v->length = length > 0 ? length : -1;
        setSweep(v, t, key, length);
        t->portaKey = (uint8_t)key;
        return;
    }
    if (t->monophonic) {
        releaseTrackVoices(pi, ti, 0);
    }

    int bank = t->bankSelect < NW4C_SOUND_BANKS ? t->bankSelect : 0;
    Nw4cNote note;
    if (p->bank[bank] == NULL || !nw4cBankNote(p->bank[bank], p->bankSize[bank], t->program, key, velocity, &note)) {
        if (nw4cTrace) {
            nw4cHostLog("nw4c: no note: bank %d (%s), program %d, key %d, velocity %d\n", bank, p->bank[bank] != NULL ? "loaded" : "none",
                        t->program, key, velocity);
        }
        return;
    }
    if (nw4cTrace) {
        nw4cHostLog("nw4c: note: bank %d, program %d, key %d, velocity %d, length %d, wave %u, adshr %d %d %d %d %d, ignore off %d\n",
                    bank, t->program, key, velocity, length, note.wave, note.attack, note.decay, note.sustain, note.hold, note.release,
                    note.ignoreNoteOff);
    }
    if (!noteStart(pi, ti, key, velocity, length, &note)) {
        notePend(pi, ti, key, velocity, length, &note);
    }
    t->portaKey = (uint8_t)key;
}

// ##############################################################################################
// # Running a track's commands until it waits                                                  #
// ##############################################################################################
static void setParam(Player* p, Track* t, int command, int value) {
    if (nw4cTrace) {
        nw4cHostLog("nw4c:   %02X = %d\n", command, value);
    }
    switch (command) {
    case 0xB0:
        p->timebase = (uint16_t)(value > 0 ? value : 48);
        break;
    case 0xB1:
        t->env[3] = (uint8_t)value;
        break;
    case 0xB2:
        t->monophonic = (uint8_t)(value != 0);
        break;
    case 0xB3:
        t->velocityRange = clampU7(value);
        break;
    case 0xB6:
        t->bankSelect = (uint8_t)(value & 3);
        break;
    case 0xC0:
        t->pan = clampU7(value);
        break;
    case 0xC1:
        t->volume = clampU7(value);
        break;
    case 0xC2:
        t->mainVolume = clampU7(value);
        break;
    case 0xC3:
        t->transpose = (int8_t)value;
        break;
    case 0xC4:
        t->bend = (int8_t)value;
        break;
    case 0xC5:
        t->bendRange = (uint8_t)value;
        break;
    case 0xC6:
        t->priority = clampU7(value);
        break;
    case 0xC7:
        t->noteWait = (uint8_t)(value != 0);
        break;
    case 0xC8:
        // As in NintendoWare, switching tie mode releases the track's notes: a tied note does
        // not end with its length (playerTick), it ends here or when JAudio stops the sound.
        t->tie = (uint8_t)(value != 0);
        t->tieVoice = -1;
        releaseTrackVoices((int)(p - sPlayers), (int)(t - p->track), 0);
        break;
    case 0xC9:
        t->portaKey = clampU7(value);
        t->portaOn = 1;
        break;
    case 0xCA:
        t->modDepth = (uint8_t)value;
        break;
    case 0xCB:
        t->modSpeed = (uint8_t)value;
        break;
    case 0xCC:
        t->modType = (uint8_t)value;
        break;
    case 0xCD:
        t->modRange = (uint8_t)value;
        break;
    case 0xCE:
        t->portaOn = (uint8_t)(value != 0);
        break;
    case 0xCF:
        t->portaTime = (uint8_t)value;
        break;
    case 0xD0:
    case 0xD1:
    case 0xD2:
    case 0xD3:
        t->env[command == 0xD3 ? 4 : command - 0xD0] = (uint8_t)value;
        break;
    case 0xD5:
        t->volume2 = clampU7(value);
        break;
    case 0xD8:
        t->lpf = clampU7(value);
        break;
    case 0xD9:
        t->fxSend = clampU7(value);
        break;
    case 0xDD:
        t->mute = (uint8_t)(value != 0);
        if (t->mute) {
            releaseTrackVoices((int)(p - sPlayers), (int)(t - p->track), value == 3);
        }
        break;
    default:
        break;  // sends B and C, surround pan (JAudio ignores it in stereo), damper, biquad
    }
}

static int compare(int op, int a, int b) {
    switch (op) {
    case 0x90:
        return a == b;
    case 0x91:
        return a >= b;
    case 0x92:
        return a > b;
    case 0x93:
        return a <= b;
    case 0x94:
        return a < b;
    default:
        return a != b;
    }
}

static void variableOp(Player* p, Track* t, int op, int index, int value) {
    int16_t* v = variable(p, t, index);
    if (v == NULL) {
        return;
    }
    int x = *v;
    switch (op) {
    case 0x80:
        x = value;
        break;
    case 0x81:
        x += value;
        break;
    case 0x82:
        x -= value;
        break;
    case 0x83:
        x *= value;
        break;
    case 0x84:
        x = value != 0 ? x / value : x;
        break;
    case 0x85:
        x = value >= 0 ? x << value : x >> -value;
        break;
    case 0x86:
        x = random16(value < 0 ? value : 0, value < 0 ? 0 : value);
        break;
    case 0x87:
        x &= value;
        break;
    case 0x88:
        x |= value;
        break;
    case 0x89:
        x ^= value;
        break;
    case 0x8A:
        x = ~value;
        break;
    case 0x8B:
        x = value != 0 ? x % value : x;
        break;
    }
    *v = (int16_t)x;
}

static void trackRun(int pi, int ti) {
    Player* p = &sPlayers[pi];
    Track* t = &p->track[ti];
    for (int guard = 0; guard < 4096 && t->active && t->wait == 0; guard++) {
        uint8_t c;
        if (!readByte(p, t, &c)) {
            break;
        }
        int prefix = 0, condition = 1;
        while (c >= 0xA0 && c <= 0xA5) {
            if (c == 0xA2) {
                condition = t->cmp;
            } else {
                prefix = c;
            }
            if (!readByte(p, t, &c)) {
                return;
            }
        }
        if (nw4cTrace) {
            nw4cHostLog("nw4c: sound %d track %d %04lX: %02X%s%s\n", p->sound, ti, (unsigned long)(t->pos - 1), c,
                        prefix != 0 ? " (prefixed)" : "", condition ? "" : " (skipped)");
        }

        if (c < 0x80) {
            int velocity = (int)readBytes(p, t, 1);
            int length = readArg(p, t, ARG_VARLEN, prefix);
            if (condition) {
                noteOn(pi, ti, c, velocity, length);
                if (t->noteWait) {
                    t->wait = length;
                }
            }
        } else if (c == 0x80 || c == 0x81) {
            int value = readArg(p, t, ARG_VARLEN, prefix);
            if (condition) {
                if (c == 0x80) {
                    t->wait = value;
                } else {
                    t->program = (uint8_t)value;
                }
            }
        } else if (c == 0x88) {
            int track = (int)readBytes(p, t, 1);
            uint32_t offset = readBytes(p, t, 3);
            if (condition && track < NW4C_TRACKS && track != ti) {
                releaseTrackVoices(pi, track, 0);
                trackReset(&p->track[track], offset);
                p->open |= (uint16_t)(1u << track);
            }
        } else if (c == 0x89 || c == 0x8A) {
            uint32_t offset = readBytes(p, t, 3);
            if (condition) {
                if (c == 0x8A) {
                    if (t->sp >= STACK_DEPTH) {
                        continue;
                    }
                    t->stack[t->sp].pos = t->pos;
                    t->stack[t->sp].loop = 0;
                    t->sp++;
                }
                t->pos = offset;
            }
        } else if (c == 0xD4) {
            int count = readArg(p, t, ARG_U8, prefix);
            if (condition && t->sp < STACK_DEPTH) {
                t->stack[t->sp].pos = t->pos;
                t->stack[t->sp].loop = 1;
                t->stack[t->sp].count = (uint8_t)count;
                t->sp++;
            }
        } else if (c >= 0xB0 && c <= 0xDF) {
            int value = readArg(p, t, c == 0xC3 || c == 0xC4 ? ARG_S8 : ARG_U8, prefix);
            if (condition) {
                setParam(p, t, c, value);
            }
        } else if (c == 0xE0 || c == 0xE1 || c == 0xE3 || c == 0xE4) {
            int value = readArg(p, t, ARG_S16, prefix);
            if (condition) {
                if (c == 0xE0) {
                    t->modDelay = (int16_t)value;
                } else if (c == 0xE1) {
                    p->tempo = (uint16_t)(value > 0 ? value : 1);
                } else if (c == 0xE3) {
                    t->sweep = (int16_t)value;
                }
            }
        } else if (c == 0xF0) {
            int sub = (int)readBytes(p, t, 1);
            if ((sub >= 0x80 && sub <= 0x8B) || (sub >= 0x90 && sub <= 0x95)) {
                int index = (int)readBytes(p, t, 1);
                int value = readArg(p, t, ARG_S16, prefix);
                if (condition) {
                    if (sub >= 0x90) {
                        t->cmp = (uint8_t)compare(sub, readVariable(p, t, index), value);
                    } else {
                        variableOp(p, t, sub, index, value);
                    }
                }
            } else {
                readBytes(p, t, 2);  // user procedure and others
            }
        } else if (c == 0xFC) {
            if (condition && t->sp > 0 && t->stack[t->sp - 1].loop) {
                StackEntry* e = &t->stack[t->sp - 1];
                if (e->count == 0) {
                    t->pos = e->pos;
                } else if (--e->count > 0) {
                    t->pos = e->pos;
                } else {
                    t->sp--;
                }
            }
        } else if (c == 0xFD) {
            if (condition) {
                while (t->sp > 0 && t->stack[t->sp - 1].loop) {
                    t->sp--;
                }
                if (t->sp > 0) {
                    t->pos = t->stack[--t->sp].pos;
                }
            }
        } else if (c == 0xFE) {
            readBytes(p, t, 2);
        } else if (c == 0xFB) {
            if (condition) {
                memset(t->env, ENV_NONE, sizeof(t->env));
            }
        } else if (c == 0xFF) {
            if (condition) {
                // The track's notes play out their length; only notes without one end here.
                t->active = 0;
                for (int i = 0; i < sVoiceCount; i++) {
                    Voice* v = &sVoices[i];
                    if (v->used && v->player == pi && v->track == ti && v->length < 0) {
                        voiceNoteOff(v);
                    }
                }
                for (int i = 0; i < PENDING_NOTES; i++) {
                    PendingNote* n = &sPending[i];
                    if (n->used && n->player == pi && n->track == ti && n->length < 0) {
                        n->noteOff = 1;
                    }
                }
            }
        } else {
            static int sReports;
            if (sReports < 16) {
                sReports++;
                nw4cHostLog("nw4c: sound %d track %d: unknown command %02X at %lX\n", p->sound, ti, c, (unsigned long)(t->pos - 1));
            }
            t->active = 0;
        }
        if (t->wait < 0) {
            t->wait = 0;
        }
    }
}

// ##############################################################################################
// # Players                                                                                    #
// ##############################################################################################
static void initLocked(const Nw4cArchive* archive) {
    sArchive = archive;
    memset(sPlayers, 0, sizeof(sPlayers));
    memset(sVoices, 0, sizeof(sVoices));
    memset(sPending, 0, sizeof(sPending));
    for (int i = 0; i < 16; i++) {
        sGlobalVars[i] = -1;
    }
    sVoiceCount = nw4cHostVoiceCount();
    if (sVoiceCount > NW4C_VOICES_MAX) {
        sVoiceCount = NW4C_VOICES_MAX;
    }
}

static int playerStartLocked(int sound, int music) {
    if (sArchive == NULL || sound < 0 || sound >= sArchive->soundCount || sArchive->sounds[sound].type != NW4C_SOUND_SEQ) {
        return -1;
    }
    const Nw4cSound* s = &sArchive->sounds[sound];
    int pi = -1;
    for (int i = 0; i < NW4C_PLAYERS; i++) {
        if (!sPlayers[i].used) {
            pi = i;
            break;
        }
    }
    if (pi < 0) {
        nw4cHostLog("nw4c: no free player for sound %d\n", sound);
        return -1;
    }
    // Held first, so the host keeps the files and waves from here on.
    nw4cHostHold(sound, 1);
    uint32_t size;
    const uint8_t* cseq = nw4cHostFile(s->file, &size);
    uint32_t dataAt = cseq != NULL && size >= 0x30 && memcmp(cseq, "CSEQ", 4) == 0 ? rd32(cseq + 0x18) : 0xFFFFFFFF;
    if (cseq == NULL || dataAt + 8 > size) {
        nw4cHostHold(sound, 0);
        return -1;
    }

    Player* p = &sPlayers[pi];
    memset(p, 0, sizeof(*p));
    p->sound = sound;
    p->music = (uint8_t)(music != 0);
    p->data = cseq + dataAt + 8;
    p->size = rd32(cseq + dataAt + 4) - 8;
    if (p->size > size - dataAt - 8) {
        p->size = size - dataAt - 8;
    }
    for (int b = 0; b < NW4C_SOUND_BANKS; b++) {
        if (s->bank[b] != NW4C_NONE && s->bank[b] < sArchive->bankCount) {
            p->bank[b] = nw4cHostFile(sArchive->bankFile[s->bank[b]], &p->bankSize[b]);
        }
    }
    p->priority = s->playerPriority;
    p->tempo = 120;
    p->timebase = 48;
    p->tempoRate = 1.0f;
    p->volume = 1.0f;
    p->pitch = 1.0f;
    p->pan = 0.5f;
    p->fxmix = 0.0f;
    p->filter = NW4C_FILTER_OFF;
    // Local variables 0-15 are JAudio's ports (nw4cPlayerWriteVariable): a port the game has not
    // written reads 0 (JASTrackPort::init), not NintendoWare's -1. A sound whose sequence waits
    // on a port the game leaves alone (most "_LV_" sounds' stop ports) ended at once on the Wii
    // and played on here until stopped.
    for (int i = 0; i < 16; i++) {
        p->vars[i] = 0;
    }
    trackReset(&p->track[0], s->startOffset);
    p->open = 1;
    if (++sPlayerSerial == 0 || sPlayerSerial > 0x7FFF) {
        sPlayerSerial = 1;
    }
    p->serial = sPlayerSerial;
    p->used = 1;
    return (int)p->serial << 8 | pi;
}

// The slot of a handle, or -1 when that player has ended.
static int slot(int handle) {
    int pi = handle & 0xFF;
    if (handle < 0 || pi >= NW4C_PLAYERS || !sPlayers[pi].used || sPlayers[pi].serial != (uint16_t)(handle >> 8)) {
        return -1;
    }
    return pi;
}

static void playerStopLocked(int handle) {
    int pi = slot(handle);
    if (pi >= 0) {
        sPlayers[pi].stopping = 1;
    }
}

static int playerVoices(int pi) {
    for (int i = 0; i < sVoiceCount; i++) {
        if (sVoices[i].used && sVoices[i].player == pi) {
            return 1;
        }
    }
    for (int i = 0; sPendingAny && i < PENDING_NOTES; i++) {
        if (sPending[i].used && sPending[i].player == pi) {
            return 1;
        }
    }
    return 0;
}

static int playerActiveLocked(int handle) {
    return slot(handle) >= 0;
}

static void playerSetMixLocked(int handle, float volume, float pitch, float pan, float fxmix, float tempo, int paused, int muted, int filter) {
    int pi = slot(handle);
    if (pi < 0) {
        return;
    }
    Player* p = &sPlayers[pi];
    p->volume = volume;
    p->pitch = pitch;
    p->pan = pan;
    p->fxmix = fxmix;
    p->tempoRate = tempo;
    p->muted = (uint8_t)(muted != 0);
    p->filter = (uint8_t)(filter < 0 ? 0 : filter > NW4C_FILTER_OFF ? NW4C_FILTER_OFF : filter);
    if (p->paused != (paused != 0)) {
        p->paused = (uint8_t)(paused != 0);
        for (int i = 0; i < sVoiceCount; i++) {
            if (sVoices[i].used && sVoices[i].player == pi) {
                nw4cHostVoicePause(i, p->paused);
                nw4cEchoPause(i, p->paused);
            }
        }
    }
}

static void playerSetTrackMixLocked(int handle, int ti, float volume, float pitch, float pan, float fxmix, int muted, int filter) {
    int pi = slot(handle);
    if (pi < 0 || ti < 0 || ti >= NW4C_TRACKS) {
        return;
    }
    Track* t = &sPlayers[pi].track[ti];
    t->extVolume = volume;
    t->extPitch = pitch;
    t->extPan = pan;
    t->extFxmix = fxmix;
    t->extMute = (uint8_t)(muted != 0);
    t->extFilter = (uint8_t)(filter < 0 ? 0 : filter > NW4C_FILTER_OFF ? NW4C_FILTER_OFF : filter);
}

static void playerWriteVariableLocked(int handle, int index, int value) {
    int pi = slot(handle);
    if (pi >= 0 && index >= 0 && index < 16) {
        sPlayers[pi].vars[index] = (int16_t)value;
    }
}

static int playerReadVariableLocked(int handle, int index) {
    int pi = slot(handle);
    if (pi >= 0 && index >= 0 && index < 16) {
        return sPlayers[pi].vars[index];
    }
    return -1;
}

// Takes the tracks that ended out of the open ones.
static void openTracksUpdate(Player* p) {
    for (int t = 0; t < NW4C_TRACKS; t++) {
        if ((p->open >> t & 1) != 0 && !p->track[t].active) {
            p->open &= (uint16_t)~(1u << t);
        }
    }
}

// ##############################################################################################
// # The game's mix without the engine lock                                                     #
// #                                                                                            #
// # The game's core gives every root track's mix each sub-frame (snd/JASTrack.cpp, seqMain),   #
// # just after its mix job woke the sound mixer's core, whose nw4cTick holds the engine lock   #
// # for the whole engine step. Taking the lock there made the game's core wait for that step   #
// # (tracks 81 ms per 100 loops in the Observatory, CIA 0.25.1 log). So the mix goes through   #
// # mailboxes instead:                                                                         #
// #   - nw4cPlayerSetMix and nw4cPlayerSetTrackMix write the values into the player's          #
// #     mailbox and count the write. Only the game's audio thread writes them.                 #
// #   - nw4cTick, at its start, applies each mailbox written since its last look, once, as the #
// #     locked calls did: a value stays until the game writes again or a track restarts.       #
// #   - The open tracks (nw4cPlayerTracks) are published at the end of each step and at the    #
// #     start of a player, with the player's handle, so the game reads them without the lock.  #
// # The values reach the engine at the same step as before: the one after the game wrote them. #
// #                                                                                            #
// # Where to look: the players are 94 KB, the tracks' mailboxes 20 KB, and a step read a line  #
// # of nearly all of it, about 985 lines, for the 3 or 4 sounds that play. An Old 3DS has no   #
// # L2 cache, so that was four fifths of the engine's time on its second core (PC test, tests/ #
// # world, 24 Dec 2026). A step now looks only at the players with a published handle          #
// # (sOpenHandle), at their open tracks (Player.open), and at the mailboxes whose byte in      #
// # sTrackMailNew or sNoteMailNew says a value came. The writer sets the byte after the value, #
// # the step clears it before it reads, so a value that comes meanwhile is read a step later.  #
// ##############################################################################################
typedef struct {
    volatile uint32_t written;  // writes so far (the game's audio thread)
    uint32_t applied;           // the count nw4cTick last applied (the mixer's core)
    volatile int handle;
    float volume, pitch, pan, fxmix, tempo;
    uint8_t paused, muted, filter;
} MixMailbox;

typedef struct {
    volatile uint32_t written;
    uint32_t applied;
    volatile int handle;
    float volume, pitch, pan, fxmix;
    uint8_t muted, filter;
} TrackMailbox;

static MixMailbox sMixMail[NW4C_PLAYERS];
static TrackMailbox sTrackMail[NW4C_PLAYERS][NW4C_TRACKS];
static volatile uint8_t sTrackMailNew[NW4C_PLAYERS][NW4C_TRACKS];
// The open tracks of each player, and the handle + 1 they belong to (0: none).
static volatile uint32_t sOpenTracks[NW4C_PLAYERS];
static volatile int sOpenHandle[NW4C_PLAYERS];

static void mailboxesClearLocked(int pi) {
    sMixMail[pi].applied = sMixMail[pi].written;
    for (int ti = 0; ti < NW4C_TRACKS; ti++) {
        sTrackMail[pi][ti].applied = sTrackMail[pi][ti].written;
    }
}

static void mailboxesApplyLocked(void) {
    for (int pi = 0; pi < NW4C_PLAYERS; pi++) {
        if (sOpenHandle[pi] == 0) {
            continue;  // no player there, and its start forgets what was written before
        }
        MixMailbox* m = &sMixMail[pi];
        uint32_t written = m->written;
        if (written != m->applied) {
            m->applied = written;
            __sync_synchronize();
            playerSetMixLocked(m->handle, m->volume, m->pitch, m->pan, m->fxmix, m->tempo, m->paused, m->muted, m->filter);
        }
        for (int ti = 0; ti < NW4C_TRACKS; ti++) {
            if (sTrackMailNew[pi][ti] == 0) {
                continue;
            }
            sTrackMailNew[pi][ti] = 0;
            __sync_synchronize();
            TrackMailbox* t = &sTrackMail[pi][ti];
            written = t->written;
            if (written != t->applied) {
                t->applied = written;
                __sync_synchronize();
                playerSetTrackMixLocked(t->handle, ti, t->volume, t->pitch, t->pan, t->fxmix, t->muted, t->filter);
            }
        }
    }
}

// The open tracks of player pi, for nw4cPlayerTracks. An ended player's tracks go to 0 before
// its handle is cleared.
static void openTracksPublishLocked(int pi) {
    const Player* p = &sPlayers[pi];
    if (p->used) {
        sOpenTracks[pi] = p->open;
        __sync_synchronize();
        sOpenHandle[pi] = ((int)p->serial << 8 | pi) + 1;
    } else if (sOpenHandle[pi] != 0) {
        sOpenTracks[pi] = 0;
        __sync_synchronize();
        sOpenHandle[pi] = 0;
    }
}

// ##############################################################################################
// # One sub-frame                                                                              #
// #                                                                                            #
// # Sequences first (as many ticks as the tempo gives), then every voice's envelope and mix.   #
// # The mix multiplies: velocity^2 x region volume x track volume x volume 2 x JAudio's child #
// # and sound volume x envelope x tremolo. Pan adds the region's, track's, child's and sound's #
// # pans; pitch adds key, bend, sweep and vibrato in semitones. The filter is the strongest of #
// # the track's (0xD8: a JAudio sIIRCutoff index, 127 none) and JAudio's for the child and the #
// # sound.                                                                                     #
// ##############################################################################################
static void playerTick(int pi) {
    Player* p = &sPlayers[pi];
    // Note lengths count down before the tracks run: a note of n ticks ends n ticks later,
    // except a tied one, which the next tied note continues (noteOn).
    for (int i = 0; i < sVoiceCount; i++) {
        Voice* v = &sVoices[i];
        if (!v->used || v->player != pi) {
            continue;
        }
        if (v->length > 0 && --v->length == 0 && !p->track[v->track].tie) {
            voiceNoteOff(v);
        }
    }
    for (int i = 0; sPendingAny && i < PENDING_NOTES; i++) {
        PendingNote* n = &sPending[i];
        if (n->used && n->player == pi && n->length > 0 && --n->length == 0 && !p->track[n->track].tie) {
            n->used = 0;  // over before its wave came
            sNotesLate++;
        }
    }
    for (int ti = 0; ti < NW4C_TRACKS; ti++) {
        Track* t = &p->track[ti];
        if ((p->open >> ti & 1) == 0 || !t->active) {
            continue;
        }
        if (t->wait > 0) {
            t->wait--;
        }
        if (t->wait == 0) {
            trackRun(pi, ti);
        }
    }
    openTracksUpdate(p);
}

// The voice's output: volume, pan (-1..1), rate, filter and echo send, as JAudio mixes a voice
// in stereo (JASChannel::updateMixer and updateAutoMixer, dsp.cpp): the volume clamped to 1, a
// sine law for the pan (0.707 a side in the centre, where the NintendoWare law keeps both at 1,
// 3 dB louder), and the channel level 0x2EE0 at half its 1.15 value. The result is in JAudio's
// mixer units; the output multiplies it by the DSP level (host/voice.c), as it does JAudio's
// own mix. The echo send is clamped to 0-1 and times the voice's own left and right volume
// (JASChannel::updateEffectorParam and updateAutoMixer, dsp.cpp's reverb volumes).
static void voiceOutput(int i, float volume, float pan, float rate, int filter, float fxmix) {
    pan = pan < -1.0f ? -1.0f : pan > 1.0f ? 1.0f : pan;
    volume = volume > 1.0f ? 1.0f : volume;
    sVoices[i].heard = volume;  // voiceRank: a voice no one hears gives way first
    volume *= JAUDIO_CHANNEL_LEVEL;
    float angle = (pan + 1.0f) * 0.25f * 3.14159265f;
    float left = cosf(angle);
    float right = sinf(angle);
    nw4cHostVoiceUpdate(i, volume * left, volume * right, rate, filter);
    fxmix = fxmix < 0.0f ? 0.0f : fxmix > 1.0f ? 1.0f : fxmix;
    nw4cEchoSet(i, volume * left * fxmix, volume * right * fxmix, rate);
}

// ##############################################################################################
// # Direct notes: single notes the game plays itself, not from a sequence                      #
// #                                                                                            #
// # The ME melodies (AudMeTrack, the notes in tune with the music) play one note at a time     #
// # from JAudio's instruments; nw4c_audio.py puts those instruments in one bank of the archive #
// # (GALAXY_ME_INSTRUMENTS). A direct note takes the engine's voices like a sequence's note,   #
// # with its own mix, and JAudio's envelope as AudMeTrack sets it:                              #
// #   attack   the ME's simple ADSR (cmdSimpleAdsr): a linear rise in so many seconds, then   #
// #            full level until the release; 0 keeps the bank's envelope                      #
// #   release  JASOscillator's direct release: bits 0-13 the length in 1/600 s, bits 14-15    #
// #            the curve, from the level reached down to silence; 0 keeps the bank's release  #
// # A handle is the slot plus the slot's serial << 8, so an ended note's handle matches none.  #
// # The waves must be in memory (the caller holds the bank's sound): a note whose wave is not  #
// # asks for it and does not sound.                                                            #
// ##############################################################################################
typedef struct {
    volatile uint8_t used;  // read without the lock by nw4cNoteActive
    uint8_t paused;
    volatile uint16_t serial;
    int filter;
    float volume, pitch, pan, fxmix;
} DirectNote;

static DirectNote sDirect[NW4C_DIRECT_NOTES];
static uint16_t sDirectSerial;

// The notes' mix reaches the engine as the players' does ("The game's mix without the engine
// lock", above). A mix left for an ended note is dropped: its handle matches none.
typedef struct {
    float volume, pitch, pan, fxmix;
    int filter, paused;
} NoteMix;

typedef struct {
    volatile uint32_t written;
    uint32_t applied;
    volatile int handle;  // -1 while the mix of another note is replaced
    NoteMix mix;
} NoteMailbox;

static NoteMailbox sNoteMail[NW4C_DIRECT_NOTES];
static volatile uint8_t sNoteMailNew[NW4C_DIRECT_NOTES];
static uint32_t sDirectUsed;  // bit di: sDirect[di].used

static int voicePaused(const Voice* v) {
    return v->player == DIRECT_PLAYER ? sDirect[v->track].paused : sPlayers[v->player].paused;
}

static int directSlot(int handle) {
    int di = handle & 0xFF;
    if (handle < 0 || di >= NW4C_DIRECT_NOTES || !sDirect[di].used || sDirect[di].serial != (uint16_t)(handle >> 8)) {
        return -1;
    }
    return di;
}

static int directVoices(int di) {
    int count = 0;
    for (int i = 0; i < sVoiceCount; i++) {
        count += sVoices[i].used && sVoices[i].player == DIRECT_PLAYER && sVoices[i].track == di;
    }
    return count;
}

static int noteOnLocked(int sound, int program, int key, int velocity, int priority, float attackSeconds) {
    if (sArchive == NULL || sound < 0 || sound >= sArchive->soundCount) {
        return -1;
    }
    uint16_t bankIndex = sArchive->sounds[sound].bank[0];
    uint32_t bankSize;
    const uint8_t* bank = bankIndex < sArchive->bankCount ? nw4cHostFile(sArchive->bankFile[bankIndex], &bankSize) : NULL;
    Nw4cNote note;
    if (bank == NULL || !nw4cBankNote(bank, bankSize, program, key, velocity, &note)) {
        return -1;
    }
    uint32_t waveSize;
    const uint8_t* cwav = nw4cHostWave(note.wave, &waveSize);
    Nw4cWave wave;
    if (cwav == NULL) {
        nw4cHostWantWave(note.wave);
        return -1;
    }
    if (!nw4cWaveParse(cwav, waveSize, &wave)) {
        return -1;
    }
    int di = -1;
    for (int i = 0; i < NW4C_DIRECT_NOTES; i++) {
        if (!sDirect[i].used) {
            di = i;
            break;
        }
    }
    if (di < 0) {
        return -1;
    }
    const uint8_t* extras = extrasFind(bankIndex, program, note.wave);
    float pitchRandom = 1.0f, volumeRandom = 1.0f;
    if (extras != NULL) {
        pitchRandom += lef32(extras + 8) * instRandom();
        volumeRandom += lef32(extras + 12) * instRandom();
    }
    int started = 0;
    for (int c = 0; c < wave.channels; c++) {
        int vi = voiceAlloc(priority, 0);
        if (vi < 0) {
            break;
        }
        Voice* v = &sVoices[vi];
        memset(v, 0, sizeof(*v));
        v->heard = 1.0f;
        v->used = 1;
        v->player = DIRECT_PLAYER;
        v->track = (uint8_t)di;
        v->key = (uint8_t)key;
        v->priority = priority;
        v->serial = ++sSerial;
        v->length = -1;
        v->ignoreNoteOff = note.ignoreNoteOff;
        v->channel = (uint8_t)c;
        v->channels = wave.channels;
        float vel = (float)velocity / 127.0f;
        v->regionVolume = (float)note.volume / 127.0f * volumeRandom;
        v->volume = vel * vel * v->regionVolume;
        v->regionPan = wave.channels == 2 ? (c == 0 ? -1.0f : 1.0f) : ((float)note.pan - 64.0f) / 63.0f;
        v->regionPitch = note.pitch * powf(2.0f, (float)(key - note.originalKey) / 12.0f) * pitchRandom;
        v->rate = (float)wave.rate;
        v->extras = extras;
        v->pitchTable = 1.0f;
        v->pitchFrom = 1.0f;
        pitchTableStep(v, 0.0f);
        v->linAttack = attackSeconds > 0.0f ? attackSeconds : 0.0f;
        v->attack = attackFactor(note.attack);
        v->decay = releaseRate(note.decay);
        v->sustainDb = squareDb(note.sustain);
        v->hold = note.hold == 0 ? 0.0f : (float)((note.hold + 1) * (note.hold + 1)) / 4.0f;
        v->release = releaseRate(note.release);
        if (v->linAttack > 0.0f) {
            v->db = VOLUME_MIN_DB;
            v->phase = ENV_ATTACK;
        } else {
            v->db = v->attack <= 0.0f ? 0.0f : VOLUME_MIN_DB;
            v->phase = v->attack <= 0.0f ? ENV_HOLD : ENV_ATTACK;
        }
        nw4cHostVoiceStart(vi, &wave, c);
        nw4cEchoStart(vi, &wave, c);
        v->wave = note.wave;
        nw4cHostHoldWave(note.wave, 1);
        started++;
    }
    if (started == 0) {
        return -1;
    }
    DirectNote* d = &sDirect[di];
    d->used = 1;
    sDirectUsed |= 1u << di;
    d->paused = 0;
    d->serial = ++sDirectSerial;
    d->filter = NW4C_FILTER_OFF;
    d->volume = 1.0f;
    d->pitch = 1.0f;
    d->pan = 0.5f;
    d->fxmix = 0.0f;
    return di | d->serial << 8;
}

static void noteSetMixLocked(int handle, float volume, float pitch, float pan, float fxmix, int filter, int paused) {
    int di = directSlot(handle);
    if (di < 0) {
        return;
    }
    DirectNote* d = &sDirect[di];
    d->volume = volume;
    d->pitch = pitch;
    d->pan = pan;
    d->fxmix = fxmix;
    d->filter = filter < 0 ? 0 : filter > NW4C_FILTER_OFF ? NW4C_FILTER_OFF : filter;
    if (d->paused != (paused != 0)) {
        d->paused = paused != 0;
        for (int i = 0; i < sVoiceCount; i++) {
            if (sVoices[i].used && sVoices[i].player == DIRECT_PLAYER && sVoices[i].track == di) {
                nw4cHostVoicePause(i, d->paused);
                nw4cEchoPause(i, d->paused);
            }
        }
    }
}

static void noteOffLocked(int handle, int directRelease) {
    int di = directSlot(handle);
    if (di < 0) {
        return;
    }
    for (int i = 0; i < sVoiceCount; i++) {
        Voice* v = &sVoices[i];
        if (!v->used || v->player != DIRECT_PLAYER || v->track != di || v->released) {
            continue;
        }
        voiceRelease(v);
        if ((directRelease & 0x3FFF) != 0) {
            v->linRelease = (float)(directRelease & 0x3FFF) / 600.0f;
            v->linCurve = (uint8_t)((directRelease >> 14) & 3);
            v->linFrom = powf(10.0f, v->db / 20.0f);
            v->linTime = 0.0f;
        }
    }
}

static void noteStopLocked(int handle) {
    int di = directSlot(handle);
    if (di < 0) {
        return;
    }
    for (int i = 0; i < sVoiceCount; i++) {
        if (sVoices[i].used && sVoices[i].player == DIRECT_PLAYER && sVoices[i].track == di) {
            voiceFree(i);
        }
    }
    sDirect[di].used = 0;
    sDirectUsed &= ~(1u << di);
}

static void noteMailboxesApplyLocked(void) {
    for (int di = 0; di < NW4C_DIRECT_NOTES; di++) {
        if (sNoteMailNew[di] == 0) {
            continue;
        }
        sNoteMailNew[di] = 0;
        __sync_synchronize();
        NoteMailbox* m = &sNoteMail[di];
        uint32_t written = m->written;
        if (written != m->applied) {
            int handle = m->handle;
            __sync_synchronize();
            NoteMix mix = m->mix;
            __sync_synchronize();
            if (m->handle != handle) {
                continue;  // another note is taking the mailbox and sets its byte when done
            }
            m->applied = written;
            noteSetMixLocked(handle, mix.volume, mix.pitch, mix.pan, mix.fxmix, mix.filter,
                             mix.paused);
        }
    }
}

static void directMix(int i) {
    Voice* v = &sVoices[i];
    DirectNote* d = &sDirect[v->track];
    if (!d->paused) {
        envelopeUpdate(v, NW4C_TICK_SECONDS * 1000.0f);
    }
    if (v->db <= VOLUME_MIN_DB && v->phase == ENV_RELEASE) {
        voiceFree(i);
        return;
    }
    float volume = v->volume * d->volume * powf(10.0f, v->db / 20.0f);
    float rate = v->rate * v->regionPitch * d->pitch;
    if (v->extras != NULL) {
        if (!d->paused) {
            pitchTableStep(v, NW4C_TICK_SECONDS);
        }
        rate *= v->pitchTable;
    }
    voiceOutput(i, volume, v->regionPan + (d->pan - 0.5f) * 2.0f, rate, d->filter, d->fxmix);
}

static void voiceMix(int i) {
    Voice* v = &sVoices[i];
    if (v->player == DIRECT_PLAYER) {
        directMix(i);
        return;
    }
    Player* p = &sPlayers[v->player];
    Track* t = &p->track[v->track];
    float ms = NW4C_TICK_SECONDS * 1000.0f;
    if (!p->paused) {
        envelopeUpdate(v, ms);
    }
    if (v->db <= VOLUME_MIN_DB && v->phase == ENV_RELEASE) {
        voiceFree(i);
        return;
    }

    // The sweep glides at every step, by the part of a tick the step covers, as NintendoWare's
    // channels update theirs at every audio frame: at each tick it went in stairs of up to 10 ms
    // (SE_SY_TALK_BUTTON_APPEAR, 20 semitones in one tick).
    if (v->sweepStep != 0.0f && !p->paused) {
        v->sweep -= v->sweepStep * (float)p->tempo * (float)p->timebase / 60.0f * NW4C_TICK_SECONDS * p->tempoRate;
        if ((v->sweepStep > 0.0f && v->sweep <= 0.0f) || (v->sweepStep < 0.0f && v->sweep >= 0.0f)) {
            v->sweep = 0.0f;
            v->sweepStep = 0.0f;
        }
    }
    float semitones = (float)t->bend / 128.0f * (float)t->bendRange + v->sweep;
    float tremolo = 1.0f, panLfo = 0.0f;
    if (t->modDepth != 0 && !p->paused) {
        if (v->lfoDelay > 0.0f) {
            v->lfoDelay -= ms;
        } else {
            v->lfoPhase += (float)t->modSpeed * 0.390625f * NW4C_TICK_SECONDS * 6.2831853f;
            if (v->lfoPhase > 6.2831853f) {
                v->lfoPhase -= 6.2831853f;
            }
            float lfo = sinf(v->lfoPhase) * (float)t->modDepth / 128.0f;
            if (t->modType == 0) {
                semitones += lfo * (float)t->modRange;
            } else if (t->modType == 1) {
                tremolo = 1.0f + lfo * 0.5f;
            } else {
                panLfo = lfo;
            }
        }
    }

    // Track volume, volume 2 and main volume are squared levels, like velocity (the DS sound
    // system's decibel-square table, kept by NintendoWare).
    float trackVolume = (float)t->volume * (float)t->volume2 * (float)t->mainVolume / (127.0f * 127.0f * 127.0f);
    float volume = v->volume * trackVolume * trackVolume * t->extVolume * p->volume * tremolo;
    volume *= powf(10.0f, v->db / 20.0f);
    if (p->muted || t->extMute || t->mute) {
        volume = 0.0f;
    }
    float pan = v->regionPan + ((float)t->pan - 64.0f) / 63.0f + (t->extPan - 0.5f) * 2.0f + (p->pan - 0.5f) * 2.0f + panLfo;
    float rate = v->rate * v->regionPitch * powf(2.0f, semitones / 12.0f) * t->extPitch * p->pitch;
    if (v->extras != NULL) {
        if (!p->paused) {
            pitchTableStep(v, NW4C_TICK_SECONDS);
        }
        rate *= v->pitchTable;
    }

    int filter = t->lpf;  // 0xD8: JAudio's sIIRCutoff index, 127 none (nw4c_audio.py, the sequences' own filters)
    if (t->extFilter < filter) {
        filter = t->extFilter;
    }
    if (p->filter < filter) {
        filter = p->filter;
    }
    // The echo send, as JASChannel::updateEffectorParam sums it: the sound's fxmix (the zone's
    // echo among it), the child track's and the sequence's.
    voiceOutput(i, volume, pan, rate, filter, p->fxmix + t->extFxmix + (float)t->fxSend / 127.0f);
}

static void tickLocked(void) {
    // The game's mix written since the last step (mailboxes, above).
    mailboxesApplyLocked();
    noteMailboxesApplyLocked();
    for (int pi = 0; pi < NW4C_PLAYERS; pi++) {
        if (sOpenHandle[pi] == 0) {
            continue;  // no player there
        }
        Player* p = &sPlayers[pi];
        if (p->stopping) {
            for (int ti = 0; p->open != 0 && ti < NW4C_TRACKS; ti++) {
                p->track[ti].active = 0;
            }
            p->open = 0;
            releaseTrackVoices(pi, -1, 0);
        } else if (!p->paused) {
            p->tickTime += (float)p->tempo * (float)p->timebase / 60.0f * NW4C_TICK_SECONDS * p->tempoRate;
            for (int guard = 0; p->tickTime >= 1.0f && guard < 64; guard++) {
                p->tickTime -= 1.0f;
                playerTick(pi);
            }
        }
    }
    pendingUpdate();
    for (int i = 0; i < sVoiceCount; i++) {
        if (!sVoices[i].used) {
            continue;
        }
        if (!voicePaused(&sVoices[i]) && !nw4cHostVoicePlaying(i)) {
            voiceFree(i);
            continue;
        }
        voiceMix(i);
    }
    // A player ends when its tracks have ended and its last voice has faded.
    for (int pi = 0; pi < NW4C_PLAYERS; pi++) {
        if (sOpenHandle[pi] == 0) {
            continue;
        }
        Player* p = &sPlayers[pi];
        if (p->open == 0 && !playerVoices(pi)) {
            nw4cHostHold(p->sound, 0);
            p->used = 0;
        }
        openTracksPublishLocked(pi);
    }
    // A direct note ends when its last voice has faded (or was taken by a more important note).
    for (uint32_t left = sDirectUsed; left != 0; left &= left - 1) {
        const int di = __builtin_ctz(left);
        if (directVoices(di) == 0) {
            sDirect[di].used = 0;
            sDirectUsed &= ~(1u << di);
        }
    }
}

// ##############################################################################################
// # The calls of nw4c.h, one at a time                                                         #
// #                                                                                            #
// # nw4cTick runs on the sound mixer's core (rvl/dsp.cpp, mixJob), the game's tracks and ME    #
// # notes call the engine from the game's core (snd/JASTrack.cpp, snd/JASChannel.cpp): every   #
// # call holds the host's engine lock (nw4cHostLock, host/nw4c_io.c) for its whole run, except #
// # the per-sub-frame mix calls (nw4cPlayerSetMix, nw4cPlayerSetTrackMix, nw4cPlayerTracks,    #
// # nw4cNoteSetMix), which go through the mailboxes above, and nw4cNoteActive.                 #
// ##############################################################################################
void nw4cSetExtras(const uint8_t* data, uint32_t size) {
    nw4cHostLock();
    setExtrasLocked(data, size);
    nw4cHostUnlock();
}

void nw4cPendingStats(unsigned long* waited, unsigned long* late) {
    nw4cHostLock();
    pendingStatsLocked(waited, late);
    nw4cHostUnlock();
}

void nw4cVoiceStats(unsigned long stolen[2], unsigned long refused[2], unsigned long full[5]) {
    nw4cHostLock();
    voiceStatsLocked(stolen, refused, full);
    nw4cHostUnlock();
}

void nw4cInit(const Nw4cArchive* archive) {
    nw4cHostLock();
    initLocked(archive);
    for (int pi = 0; pi < NW4C_PLAYERS; pi++) {
        mailboxesClearLocked(pi);
        openTracksPublishLocked(pi);
    }
    nw4cHostUnlock();
}

int nw4cPlayerStart(int sound, int music) {
    nw4cHostLock();
    int result = playerStartLocked(sound, music);
    if (result >= 0) {
        // A new player: no mix of an earlier one in its mailboxes, its open tracks published.
        mailboxesClearLocked(result & 0xFF);
        openTracksPublishLocked(result & 0xFF);
    }
    nw4cHostUnlock();
    return result;
}

void nw4cPlayerStop(int handle) {
    nw4cHostLock();
    playerStopLocked(handle);
    nw4cHostUnlock();
}

int nw4cPlayerActive(int handle) {
    nw4cHostLock();
    int result = playerActiveLocked(handle);
    nw4cHostUnlock();
    return result;
}

// Without the lock: the next nw4cTick applies it (mailboxes, above).
void nw4cPlayerSetMix(int handle, float volume, float pitch, float pan, float fxmix, float tempo, int paused, int muted, int filter) {
    int pi = handle & 0xFF;
    if (handle < 0 || pi >= NW4C_PLAYERS) {
        return;
    }
    MixMailbox* m = &sMixMail[pi];
    m->handle = handle;
    m->volume = volume;
    m->pitch = pitch;
    m->pan = pan;
    m->fxmix = fxmix;
    m->tempo = tempo;
    m->paused = (uint8_t)(paused != 0);
    m->muted = (uint8_t)(muted != 0);
    m->filter = (uint8_t)(filter < 0 ? 0 : filter > NW4C_FILTER_OFF ? NW4C_FILTER_OFF : filter);
    __sync_synchronize();
    m->written = m->written + 1;
}

// Without the lock: the next nw4cTick applies it (mailboxes, above).
void nw4cPlayerSetTrackMix(int handle, int ti, float volume, float pitch, float pan, float fxmix, int muted, int filter) {
    int pi = handle & 0xFF;
    if (handle < 0 || pi >= NW4C_PLAYERS || ti < 0 || ti >= NW4C_TRACKS) {
        return;
    }
    TrackMailbox* t = &sTrackMail[pi][ti];
    t->handle = handle;
    t->volume = volume;
    t->pitch = pitch;
    t->pan = pan;
    t->fxmix = fxmix;
    t->muted = (uint8_t)(muted != 0);
    t->filter = (uint8_t)(filter < 0 ? 0 : filter > NW4C_FILTER_OFF ? NW4C_FILTER_OFF : filter);
    __sync_synchronize();
    t->written = t->written + 1;
    __sync_synchronize();
    sTrackMailNew[pi][ti] = 1;
}

void nw4cPlayerWriteVariable(int handle, int index, int value) {
    nw4cHostLock();
    playerWriteVariableLocked(handle, index, value);
    nw4cHostUnlock();
}

int nw4cPlayerReadVariable(int handle, int index) {
    nw4cHostLock();
    int result = playerReadVariableLocked(handle, index);
    nw4cHostUnlock();
    return result;
}

int nw4cNoteOn(int sound, int program, int key, int velocity, int priority, float attackSeconds) {
    nw4cHostLock();
    int result = noteOnLocked(sound, program, key, velocity, priority, attackSeconds);
    nw4cHostUnlock();
    return result;
}

// Without the lock: the next nw4cTick applies it (mailboxes, above).
void nw4cNoteSetMix(int handle, float volume, float pitch, float pan, float fxmix, int filter, int paused) {
    int di = handle & 0xFF;
    if (handle < 0 || di >= NW4C_DIRECT_NOTES) {
        return;
    }
    NoteMailbox* m = &sNoteMail[di];
    if (m->handle != handle) {
        m->handle = -1;
        __sync_synchronize();
    }
    m->mix = (NoteMix){volume, pitch, pan, fxmix, filter, paused};
    __sync_synchronize();
    m->handle = handle;
    __sync_synchronize();
    m->written = m->written + 1;
    __sync_synchronize();
    sNoteMailNew[di] = 1;
}

void nw4cNoteOff(int handle, int directRelease) {
    nw4cHostLock();
    noteOffLocked(handle, directRelease);
    nw4cHostUnlock();
}

void nw4cNoteStop(int handle) {
    nw4cHostLock();
    noteStopLocked(handle);
    nw4cHostUnlock();
}

// Without the lock: the thread that asks is the one that starts notes, nw4cTick only ends them.
// A note ending during the call is seen one sub-frame later.
int nw4cNoteActive(int handle) {
    return directSlot(handle) >= 0;
}

void nw4cTick(void) {
    nw4cHostLock();
    tickLocked();
    nw4cHostUnlock();
}

// Without the lock: the tracks published by the last step (or the player's start).
uint32_t nw4cPlayerTracks(int handle) {
    int pi = handle & 0xFF;
    if (handle < 0 || pi >= NW4C_PLAYERS || sOpenHandle[pi] != handle + 1) {
        return 0;
    }
    __sync_synchronize();
    uint32_t bits = sOpenTracks[pi];
    __sync_synchronize();
    return sOpenHandle[pi] == handle + 1 ? bits : 0;
}
