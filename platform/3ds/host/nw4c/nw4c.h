// The NW4C sound engine: the game's sound effects and sequenced music from Ogu's NW4C archive
// (sdmc:/smg/files/NW4C/Galaxy.bcsar), played on the 3DS DSP's own voices.
//
// This is the portable core, plain C with no 3DS calls, so the same code also runs on the PC in
// _workspace/tools/nw4c/render (a test program that writes sounds to WAV files):
//   nw4c_archive.c  the archive's index: sounds, banks, files and waves, found by name
//   nw4c_bank.c     banks (CBNK: instrument, key and velocity regions) and waves (CWAV)
//   nw4c_seq.c      the sequence player (CSEQ): tracks, variables, notes, envelopes, voices
// The host supplies the files and the voices (the nw4cHost* functions at the end): on the 3DS
// platform/3ds/host/nw4c_io.c (loading and caches) and host/voice.c (ndsp channels).
//
// The game side stays JAudio's: snd/JASTrack.cpp turns a JAudio track into a player of this
// engine, and snd/JAUSeqCollection.cpp, snd/JAUSeqDataBlockMgr.cpp answer "is the sequence
// ready" from it. The plan is _workspace/plans/audio_nw4c.md.
//
// All multi-byte values in the NW4C files are little-endian, and every reference (a type and
// an offset) counts from the start of the structure that holds it.

#ifndef NW4C_H
#define NW4C_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ##############################################################################################
// # The archive index (nw4c_archive.c)                                                         #
// #                                                                                            #
// # Built once from the archive's INFO and STRG blocks, which are freed afterwards: only what  #
// # playing needs is kept (about 200 KB). Sounds are found by the hash of their name, the     #
// # game's JAudio name (SE_SY_COIN...).                                                        #
// ##############################################################################################
enum {
    NW4C_SOUND_NONE = 0,
    NW4C_SOUND_SEQ = 1,     // a sequence (CSEQ) with up to 4 banks
    NW4C_SOUND_STREAM = 2,  // a stream (.bcstm, an external file): host/stream.c plays it
    NW4C_SOUND_WAVE = 3,    // a wave sound (CWSD): the Wii remote speaker sounds, not played
};

#define NW4C_NONE 0xFFFF
#define NW4C_SOUND_BANKS 4

typedef struct {
    uint32_t nameHash;
    uint16_t file;  // the sequence's file
    uint8_t type;
    uint8_t volume;           // the archive's sound volume, 0-255 (127 = 1.0)
    uint8_t playerPriority;   // 0-127
    uint8_t channelPriority;  // the sequence's voice priority, 0-127
    uint16_t allocTracks;     // bit n: track n may be opened
    uint32_t startOffset;     // where track 0 starts in the sequence's data
    uint16_t bank[NW4C_SOUND_BANKS];  // bank indices, NW4C_NONE when unused
} Nw4cSound;

typedef struct {
    uint32_t offset;  // in the archive file
    uint32_t size;    // 0: external or missing
} Nw4cSpan;

typedef struct Nw4cArchive {
    int soundCount;
    Nw4cSound* sounds;
    uint16_t* byHash;  // sound indices sorted by name hash
    int fileCount;
    Nw4cSpan* files;
    int bankCount;
    uint16_t* bankFile;
    uint16_t waveArchiveFile;  // the CWAR holding every wave (archive 0)
    int waveCount;
    Nw4cSpan* waves;  // the CWAVs inside it
    int streamCount;
    struct Nw4cStreamPath {
        uint16_t sound;
        char path[42];
    }* streams;
} Nw4cArchive;

uint32_t nw4cNameHash(const char* name);
// From the archive's INFO and STRG block bodies (after their 8-byte headers) and the archive
// offset of the FILE block's body. 0 on a broken archive.
int nw4cArchiveBuild(Nw4cArchive* archive, const uint8_t* info, uint32_t infoSize, const uint8_t* strg, uint32_t strgSize,
                     uint32_t fileBody);
// From the start of the wave archive (its header and INFO block) and its offset in the archive.
int nw4cArchiveSetWaves(Nw4cArchive* archive, const uint8_t* cwar, uint32_t size, uint32_t cwarOffset);
// The sound with this name, or -1.
int nw4cFindSound(const Nw4cArchive* archive, const char* name);
// A stream's file, relative to the archive's folder ("stream/3483.bcstm"), or NULL.
const char* nw4cStreamPath(const Nw4cArchive* archive, int sound);

// ##############################################################################################
// # Banks and waves (nw4c_bank.c)                                                              #
// ##############################################################################################
typedef struct {
    uint16_t wave;  // index in the wave archive
    uint8_t originalKey;
    uint8_t volume;  // 0-127
    uint8_t pan;     // 0-127, 64 = centre
    uint8_t ignoreNoteOff;
    uint8_t keyGroup;
    float pitch;  // the region's tuning, a frequency ratio
    uint8_t attack, decay, sustain, hold, release;
} Nw4cNote;

// The note a program plays at this key and velocity. 0 when the bank has none.
int nw4cBankNote(const uint8_t* bank, uint32_t size, int program, int key, int velocity, Nw4cNote* note);
// The waves a bank can play (indices in the wave archive). Returns how many, up to max.
int nw4cBankWaves(const uint8_t* bank, uint32_t size, uint16_t* waves, int max);
// The waves a program can play at keys keyLo..keyHi, at any velocity (repeats possible).
// Returns how many, or -1 when there are more than max.
int nw4cBankKeyWaves(const uint8_t* bank, uint32_t size, int program, int keyLo, int keyHi, uint16_t* waves, int max);

enum { NW4C_PCM8 = 0, NW4C_PCM16 = 1, NW4C_DSPADPCM = 2 };

typedef struct {
    uint8_t encoding;
    uint8_t loop;
    uint8_t channels;
    uint32_t rate;
    uint32_t loopStart;
    uint32_t loopEnd;  // also the length in samples
    const uint8_t* data[2];
    // The DSP-ADPCM coefficients (16) and the start and loop contexts (predictor/scale, two
    // history samples each), as stored in the file.
    const int16_t* adpcm[2];
} Nw4cWave;

// A wave (CWAV file) in memory. 0 when it is broken.
int nw4cWaveParse(const uint8_t* cwav, uint32_t size, Nw4cWave* wave);

// The waves a sound's notes can play (nw4c_waves.c), from its sequence file (the whole CSEQ),
// the start of its track 0 and its banks (NULL when unused). Returns how many, or -1 when the
// sequence could not be followed or has more than max. *complete is 0 when the sound can also
// play waves known only when its notes play (a program from a variable): those the host loads
// then (nw4cHostWantWave).
int nw4cSoundWaves(const uint8_t* cseq, uint32_t cseqSize, uint32_t start, const uint8_t* const bank[NW4C_SOUND_BANKS],
                   const uint32_t bankSize[NW4C_SOUND_BANKS], uint16_t* waves, int max, int* complete);

// ##############################################################################################
// # The sequence player (nw4c_seq.c)                                                           #
// #                                                                                            #
// # nw4cTick runs every 2.5 ms of audio (JAudio's sub-frame: 80 samples at 32 kHz), on the     #
// # sound mixer's core (rvl/dsp.cpp, mixJob). The other calls come from JAudio's tracks and    #
// # ME notes on the game's core (snd/JASTrack.cpp, snd/JASChannel.cpp). Each call holds the    #
// # host's engine lock (nw4cHostLock) for its whole run, so they never overlap, except the     #
// # calls made every sub-frame, nw4cPlayerSetMix, nw4cPlayerSetTrackMix, nw4cPlayerTracks,     #
// # nw4cNoteSetMix and nw4cNoteActive: they use mailboxes that nw4cTick reads at its start and #
// # fills at its end (nw4c_seq.c).                                                             #
// ##############################################################################################
#define NW4C_PLAYERS 40
#define NW4C_TRACKS 16
#define NW4C_VOICES_MAX 24
#define NW4C_TICK_SECONDS 0.0025f
#define NW4C_FILTER_OFF 127  // JAudio's cutoff index for no filter (sIIRCutoff[127])

void nw4cInit(const Nw4cArchive* archive);
// A player for this sound (its files and waves must be resident), or -1. The handle (slot and
// serial) stops matching once the player has ended, so a stale handle never reaches the next
// sound in the same slot.
// `music`: a JAISeq's sequence, whose audible notes no sound effect takes (voiceAlloc).
int nw4cPlayerStart(int sound, int music);
// Stops the sequence and releases its notes; the player ends when the last voice has faded.
void nw4cPlayerStop(int player);
// 0 once the sequence and its voices are done (the player is then free again).
int nw4cPlayerActive(int player);
// JAudio's mix for the whole sound: volume, pitch (a ratio), pan (0-1, 0.5 centre), echo send
// (fxmix, 0-1: added to the tracks' own, nw4c_echo.c), tempo ratio, pause, mute and the low-pass
// filter (JAudio cutoff index, NW4C_FILTER_OFF for none).
void nw4cPlayerSetMix(int player, float volume, float pitch, float pan, float fxmix, float tempo, int paused, int muted, int filter);
// The same for one track (a JAudio child track).
void nw4cPlayerSetTrackMix(int player, int track, float volume, float pitch, float pan, float fxmix, int muted, int filter);
// A port written by the game: the sequence's local variable of the same number (Ogu's pysar2
// maps ports 0-15 to local variables 0-15).
void nw4cPlayerWriteVariable(int player, int variable, int value);
int nw4cPlayerReadVariable(int player, int variable);
// Bit n: track n is open.
uint32_t nw4cPlayerTracks(int player);
void nw4cTick(void);

// Direct notes (nw4c_seq.c): one note of a sound's first bank, played by the game itself (the ME
// melodies). attackSeconds: a linear attack to full level held until the release, 0 for the
// bank's envelope. directRelease: JAudio's (bits 0-13 length in 1/600 s, 14-15 curve), 0 for
// the bank's release. Returns a handle, or -1 (no voice, or the wave is not in memory yet).
#define NW4C_DIRECT_NOTES 32
int nw4cNoteOn(int sound, int program, int key, int velocity, int priority, float attackSeconds);
void nw4cNoteSetMix(int note, float volume, float pitch, float pan, float fxmix, int filter, int paused);
void nw4cNoteOff(int note, int directRelease);
void nw4cNoteStop(int note);
int nw4cNoteActive(int note);
// Notes that waited for their wave (nw4cHostWantWave), and those dropped because it came too
// late (or no slot was free to wait in).
void nw4cPendingStats(unsigned long* waited, unsigned long* late);
// Notes that took a busy voice (by the kind of note they took it from) and notes that found
// none, [0] sound effects and [1] music, since the start.
// full: the voices at the last time all were busy (silent, held, released, music) and how many times.
void nw4cVoiceStats(unsigned long stolen[2], unsigned long refused[2], unsigned long full[5]);
// Non-zero: every command run is logged (for the PC test program).
extern int nw4cTrace;
// Galaxy.jaudio, read whole by the host and kept: what JAudio's instruments have and a CBNK
// cannot hold (random pitch and volume, pitch tables; nw4c_seq.c). None: they are left out.
void nw4cSetExtras(const uint8_t* data, uint32_t size);

// ##############################################################################################
// # The echo sends (nw4c_echo.c)                                                               #
// #                                                                                            #
// # The engine follows its voices here (start, send gains and rate, pause, stop); the mixer of  #
// # the game's echo lines adds every voice's send to their left and right input, once per     #
// # sub-frame: samples at outRate, times scale (the mixer's units for a full-scale sample).    #
// # Returns how many voices were heard in the echo.                                            #
// ##############################################################################################
void nw4cEchoStart(int voice, const Nw4cWave* wave, int channel);
void nw4cEchoSet(int voice, float left, float right, float rate);
void nw4cEchoStop(int voice);
void nw4cEchoPause(int voice, int paused);
int nw4cEchoMix(int32_t* left, int32_t* right, int samples, int outRate, float scale);

// ##############################################################################################
// # What the host supplies                                                                     #
// ##############################################################################################
// A file of the archive (sequence or bank) already in memory, or NULL.
const uint8_t* nw4cHostFile(uint16_t file, uint32_t* size);
// A wave of the wave archive already in memory the DSP can read, or NULL.
const uint8_t* nw4cHostWave(uint16_t wave, uint32_t* size);
// Keeps (1) or lets go (0) of a sound's files and waves while a player uses them.
void nw4cHostHold(int sound, int hold);
// A note needs this wave, not in memory: the host loads it soon (the note waits, nw4c_seq.c).
void nw4cHostWantWave(uint16_t wave);
// Keeps (1) or lets go (0) of one wave while a voice plays it.
void nw4cHostHoldWave(uint16_t wave, int hold);
int nw4cHostVoiceCount(void);
// 0 while a voice cannot play (the 3DS lends some voices only while the music leaves them free).
int nw4cHostVoiceAvailable(int voice);
// Starts one channel of a wave on a voice, silent: the first update sets its mix.
void nw4cHostVoiceStart(int voice, const Nw4cWave* wave, int channel);
// Volume of the left and right output, playback rate in Hz, filter (JAudio cutoff index).
void nw4cHostVoiceUpdate(int voice, float left, float right, float rate, int filter);
void nw4cHostVoiceStop(int voice);
void nw4cHostVoicePause(int voice, int paused);
// 0 once a voice's wave has played to its end (waves without a loop).
int nw4cHostVoicePlaying(int voice);
void nw4cHostLog(const char* format, ...);
// The engine lock: taken by every call of the sequence player (nw4c_seq.c) for its whole run,
// except the calls made every sub-frame (mailboxes), never twice by the same thread. The host
// calls above run with it held.
void nw4cHostLock(void);
void nw4cHostUnlock(void);

#ifdef __cplusplus
}
#endif

#endif
