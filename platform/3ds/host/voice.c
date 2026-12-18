// The voices of the NW4C engine (nw4c/nw4c.h): one ndsp channel each, the 3DS DSP's own mixing.
//
// ndsp has 24 channels: 0 is JAudio's software mix (audio.c, still used by the ME melodies),
// 16-23 the streamed music (stream.c), and 1-15 these voices. Voices 15 to 21 borrow channels
// 16-22 while no stream holds them (hostStreamHoldsChannel): a stereo stream leaves 2 of its
// slot's 4 free, and the second slot is free most of the time. A stream takes its channels
// back at once: a borrowed voice on them stops, and the engine sees it as ended and does not
// give it new notes until the stream lets go (nw4cHostVoiceAvailable). Channel 23 is never
// borrowed: the loading screen's sounds play on it (loading.c). A voice plays one channel of a
// wave from linear memory (nw4c_io.c loads it there): DSP-ADPCM, PCM16 or PCM8. A wave that
// loops from its start is one looping buffer; one that loops from further in is two buffers,
// the intro and then the looping part with the ADPCM context the wave stores for its loop
// start (loop starts are on 14-sample frames in Ogu's waves).
//
// The filter is JAudio's: the game picks one of the 128 entries of sIIRCutoff (JASCalc.cpp)
// for its sounds (AudSeStrategy.cpp: 3 under water), and the sequences ask for one with their
// low-pass command. The entry's four coefficients are taken as
//   y = (c0 x + c1 x[-1] + c2 y[-1] + c3 y[-2]) / 32768
// (entry 127, {0x7FFF, 0, 0, 0}, passes the sound unchanged) and set as the channel's biquad.

#include "host.h"
#include "nw4c/nw4c.h"

#include <3ds.h>
#include <string.h>

#define VOICE_FIRST_CHANNEL 1
#define VOICE_OWN 15                // channels 1-15, always the voices'
#define VOICE_LENT_FIRST_CHANNEL 16 // the streams' (stream.c), borrowed while free
#define VOICE_LENT 7                // channels 16-22
#define VOICE_COUNT (VOICE_OWN + VOICE_LENT)

extern const short sIIRCutoff[128][4];  // src/JSystem/JAudio2/JASCalc.cpp

// ##############################################################################################
// # The DSP voices' timeline                                                                   #
// #                                                                                            #
// # The engine steps every 2.5 ms of audio (nw4cTick, one JAudio subframe), but the mixer runs #
// # the subframes of a whole output buffer (7 to 10 of them) back to back, in microseconds    #
// # (rvl/dsp.cpp). Set on ndsp at once, a DSP voice would only keep the last step's rate and  #
// # mix of each buffer: pitch sweeps went up in 20 ms stairs and notes started together. So   #
// # the engine's calls are queued with their subframe (hostVoiceSubframe, before each tick),  #
// # and the ndsp callback (hostVoiceFrame, every DSP frame of 4.9 ms) runs the ones due,       #
// # about two subframes a frame, as the Wii's DSP took them a subframe at a time. The queue   #
// # trails the engine by at most one buffer, and jumps ahead when it falls further behind.    #
// # Software voices (15 to 63) are mixed a subframe at a time already (nw4c_echo.c).          #
// ##############################################################################################
enum { CMD_START, CMD_UPDATE, CMD_STOP, CMD_PAUSE };

typedef struct {
    uint32_t subframe;
    uint8_t type, voice;
    int16_t value;  // update: the filter, start: the wave's channel, pause: paused
    union {
        struct {
            float left, right, rate;
        } mix;
        Nw4cWave wave;  // a copy: the engine passes its own local one
    };
} Command;

#define QUEUE_SIZE 1024     // a power of two
#define LAG_MAX 30          // subframes (75 ms) the voices may trail the engine
#define LAG_KEEP 10         // where they jump to when they trail more
#define FRAME_SUBFRAMES 1.95554f  // an ndsp frame (160 samples at 32728 Hz) in 2.5 ms subframes

static Command sQueue[QUEUE_SIZE];
static volatile uint32_t sHead;      // written by the engine's calls (engine lock)
static volatile uint32_t sTail;      // written by the ndsp thread
static volatile uint32_t sSubframe;  // the engine's subframe (the mixer's core)
static uint32_t sPlayed;             // the subframe the ndsp thread has reached
static float sPlayedPart;

typedef struct {
    // The ndsp thread's.
    ndspWaveBuf buf[2];
    ndspAdpcmData ctx[2];
    int buffers;
    int looping;
    int filter;
    volatile uint32_t startsDone;
    // The engine's: what it queued last.
    uint32_t startsQueued;
    float left, right, rate;
    int queuedFilter;
} Voice;

static Voice sVoices[VOICE_COUNT];

static Command* queueNext(int type, int i) {
    if (!hostAudioActive() || sHead - sTail >= QUEUE_SIZE) {
        return NULL;  // shortcut: a full queue drops the call, only while ndsp stalls (no callbacks)
    }
    Command* c = &sQueue[sHead % QUEUE_SIZE];
    c->subframe = sSubframe;
    c->type = (uint8_t)type;
    c->voice = (uint8_t)i;
    return c;
}

static void queueCommit(void) {
    __sync_synchronize();
    sHead = sHead + 1;
}

void hostVoiceSubframe(void) {
    sSubframe = sSubframe + 1;
}

int nw4cHostVoiceCount(void) {
    return VOICE_COUNT;
}

static int voiceChannel(int i) {
    return i < VOICE_OWN ? VOICE_FIRST_CHANNEL + i : VOICE_LENT_FIRST_CHANNEL + i - VOICE_OWN;
}

int nw4cHostVoiceAvailable(int i) {
    return i >= 0 && i < VOICE_COUNT && !hostStreamHoldsChannel(voiceChannel(i));
}

static void setFilter(int ch, Voice* v, int filter) {
    if (filter == v->filter) {
        return;
    }
    v->filter = filter;
    if (filter < 0 || filter >= NW4C_FILTER_OFF) {
        ndspChnIirBiquadSetEnable(ch, false);
        return;
    }
    const short* c = sIIRCutoff[filter];
    ndspChnIirBiquadSetParamsCustomFilter(ch, 1.0f, -c[2] / 32768.0f, -c[3] / 32768.0f, c[0] / 32768.0f, c[1] / 32768.0f, 0.0f);
    ndspChnIirBiquadSetEnable(ch, true);
}

// The ndsp thread's side: a queued start, from the copy of the wave.
static void runStart(Voice* v, int ch, const Nw4cWave* w, int c) {
    ndspChnWaveBufClear(ch);
    ndspChnReset(ch);
    memset(v->buf, 0, sizeof(v->buf));
    memset(v->ctx, 0, sizeof(v->ctx));
    v->filter = -1;
    ndspChnSetInterp(ch, NDSP_INTERP_POLYPHASE);
    u16 format = w->encoding == NW4C_DSPADPCM ? NDSP_FORMAT_MONO_ADPCM : w->encoding == NW4C_PCM16 ? NDSP_FORMAT_MONO_PCM16 : NDSP_FORMAT_MONO_PCM8;
    ndspChnSetFormat(ch, format);
    if (w->encoding == NW4C_DSPADPCM) {
        ndspChnSetAdpcmCoefs(ch, (u16*)w->adpcm[c]);
    }
    ndspChnSetRate(ch, (float)w->rate);
    float mix[12] = {0};
    ndspChnSetMix(ch, mix);
    setFilter(ch, v, NW4C_FILTER_OFF);

    // Where a sample starts in the data: ADPCM in 8-byte frames of 14 samples.
    u32 loopStart = w->loop ? w->loopStart : w->loopEnd;
    u32 loopFrame = loopStart / 14;
    const u8* loopData = w->encoding == NW4C_DSPADPCM ? w->data[c] + loopFrame * 8
                         : w->encoding == NW4C_PCM16  ? w->data[c] + loopStart * 2
                                                      : w->data[c] + loopStart;
    u32 loopSample = w->encoding == NW4C_DSPADPCM ? loopFrame * 14 : loopStart;
    if (w->encoding == NW4C_DSPADPCM) {
        const int16_t* a = w->adpcm[c];
        v->ctx[0].index = (u16)(a[16] & 0xFF);
        v->ctx[0].history0 = a[17];
        v->ctx[0].history1 = a[18];
        v->ctx[1].index = (u16)(a[19] & 0xFF);
        v->ctx[1].history0 = a[20];
        v->ctx[1].history1 = a[21];
    }
    v->looping = w->loop;
    if (w->loop && loopSample == 0) {
        v->buf[0].data_vaddr = w->data[c];
        v->buf[0].nsamples = w->loopEnd;
        v->buf[0].looping = true;
        v->buffers = 1;
    } else {
        v->buf[0].data_vaddr = w->data[c];
        v->buf[0].nsamples = w->loop ? loopSample : w->loopEnd;
        v->buffers = 1;
        if (w->loop) {
            v->buf[1].data_vaddr = loopData;
            v->buf[1].nsamples = w->loopEnd - loopSample;
            v->buf[1].looping = true;
            v->buffers = 2;
        }
    }
    for (int b = 0; b < v->buffers; b++) {
        v->buf[b].adpcm_data = w->encoding == NW4C_DSPADPCM ? &v->ctx[b] : NULL;
        ndspChnWaveBufAdd(ch, &v->buf[b]);
    }
}

static void runCommand(const Command* c) {
    Voice* v = &sVoices[c->voice];
    int ch = voiceChannel(c->voice);
    if (hostStreamHoldsChannel(ch)) {
        // The stream has it back (stream.c resets it): the voice leaves it alone.
        v->buffers = 0;
        if (c->type == CMD_START) {
            __sync_synchronize();
            v->startsDone = v->startsDone + 1;
        }
        return;
    }
    switch (c->type) {
    case CMD_START:
        runStart(v, ch, &c->wave, c->value);
        __sync_synchronize();
        v->startsDone = v->startsDone + 1;
        break;
    case CMD_UPDATE:
        if (v->buffers != 0) {
            float mix[12] = {c->mix.left, c->mix.right};
            ndspChnSetMix(ch, mix);
            ndspChnSetRate(ch, c->mix.rate);
            setFilter(ch, v, c->value);
        }
        break;
    case CMD_STOP:
        if (v->buffers != 0) {
            ndspChnWaveBufClear(ch);
            v->buffers = 0;
        }
        break;
    case CMD_PAUSE:
        if (v->buffers != 0) {
            ndspChnSetPaused(ch, c->value != 0);
        }
        break;
    }
}

void hostVoiceFrame(void) {
    uint32_t now = sSubframe;
    sPlayedPart += FRAME_SUBFRAMES;
    uint32_t step = (uint32_t)sPlayedPart;
    sPlayedPart -= (float)step;
    sPlayed += step;
    if ((int32_t)(now - sPlayed) > LAG_MAX) {
        sPlayed = now - LAG_KEEP;
    } else if ((int32_t)(sPlayed - now) > 0) {
        sPlayed = now;  // nothing queued past the engine's step
    }
    while (sTail != sHead) {
        __sync_synchronize();
        const Command* c = &sQueue[sTail % QUEUE_SIZE];
        if ((int32_t)(c->subframe - sPlayed) > 0) {
            break;
        }
        runCommand(c);
        __sync_synchronize();
        sTail = sTail + 1;
    }
}

// The engine's side: each call is queued for the ndsp thread (above).
void nw4cHostVoiceStart(int i, const Nw4cWave* w, int c) {
    if (i < 0 || i >= VOICE_COUNT) {
        return;
    }
    Command* cmd = queueNext(CMD_START, i);
    if (cmd == NULL) {
        return;
    }
    cmd->value = (int16_t)c;
    cmd->wave = *w;
    queueCommit();
    Voice* v = &sVoices[i];
    v->startsQueued++;
    v->left = v->right = v->rate = -1.0f;  // the first update is always queued
    v->queuedFilter = -1;
}

void nw4cHostVoiceUpdate(int i, float left, float right, float rate, int filter) {
    if (i < 0 || i >= VOICE_COUNT) {
        return;
    }
    Voice* v = &sVoices[i];
    // The engine's volumes are JAudio's mixer units: as JAudio's own mix, the output gets them
    // times the DSP level and, on the speakers, their gain (audio.c).
    const float out = rvlDspOutputLevel() * hostAudioOutputGain();
    left *= out;
    right *= out;
    if (left == v->left && right == v->right && rate == v->rate && filter == v->queuedFilter) {
        return;
    }
    Command* cmd = queueNext(CMD_UPDATE, i);
    if (cmd == NULL) {
        return;
    }
    cmd->value = (int16_t)filter;
    cmd->mix.left = left;
    cmd->mix.right = right;
    cmd->mix.rate = rate;
    queueCommit();
    v->left = left, v->right = right, v->rate = rate, v->queuedFilter = filter;
}

void nw4cHostVoiceStop(int i) {
    if (i >= 0 && i < VOICE_COUNT && queueNext(CMD_STOP, i) != NULL) {
        queueCommit();
    }
}

void nw4cHostVoicePause(int i, int paused) {
    if (i >= 0 && i < VOICE_COUNT) {
        Command* cmd = queueNext(CMD_PAUSE, i);
        if (cmd != NULL) {
            cmd->value = (int16_t)(paused != 0);
            queueCommit();
        }
    }
}

// A wave without a loop has played out when its buffer is done. A start still queued plays.
int nw4cHostVoicePlaying(int i) {
    if (!nw4cHostVoiceAvailable(i)) {
        return 0;  // out of range, or a borrowed channel the stream took back
    }
    Voice* v = &sVoices[i];
    if (v->startsDone != v->startsQueued) {
        return 1;
    }
    __sync_synchronize();
    return v->buffers != 0 && (v->looping || v->buf[v->buffers - 1].status != NDSP_WBUF_DONE);
}
