// ##############################################################################################
// # The echo sends of the NW4C voices                                                          #
// #                                                                                            #
// # On the Wii every sound sends part of itself into the game's echo lines (AudEffector.cpp:   #
// # four lines of 160 ms with an 8-tap filter, run by the DSP): the send is the sound's fxmix,  #
// # the zone's echo (AudEffector::mFxSend, given by AudSeStrategy to the sounds that use it)    #
// # plus the sequence's own (JAudio parameter 2, NW4C command 0xD9), times the voice's volume   #
// # and pan (JASChannel::updateAutoMixer, updateMixer).                                        #
// #                                                                                            #
// # The NW4C voices play on the 3DS DSP (host/voice.c), which cannot run those lines: ndsp     #
// # gives no access to its auxiliary buses (libctru leaves their callback a TODO). So each     #
// # voice with a send is followed here as well: its wave is decoded on the CPU, resampled and   #
// # added at the send's level to the echo lines' input, the buffers JAudio's own mixer fills   #
// # (rvl/dsp.cpp, reverb lines 2 and 3: the left and right echo of JAudio's auto mixer). Only  #
// # the echo comes from here; the voice itself is still the DSP's.                             #
// #                                                                                            #
// # The engine (nw4c_seq.c) calls the functions below next to the host's voice functions; the  #
// # mixer (dsp.cpp on the 3DS, render.c on the PC) calls nw4cEchoMix once per sub-frame. They  #
// # may run on different cores: a voice's start is published last (its serial), and the mixer  #
// # starts decoding a voice again when it sees a new serial.                                   #
// ##############################################################################################
#include "nw4c.h"

typedef struct {
    // Written by the engine.
    Nw4cWave wave;
    int channel;
    volatile uint32_t serial;  // raised at every start, after the fields above
    volatile uint8_t on, paused;
    volatile float left, right, rate;  // the send's gains (volume x pan x send), the wave's rate
    // The mixer's own.
    uint32_t seen;
    int ended;
    double pos;
    int decoded, hist1, hist2;
    int16_t last[2];
} EchoVoice;

static EchoVoice sEcho[NW4C_VOICES_MAX];

void nw4cEchoStart(int i, const Nw4cWave* wave, int channel) {
    if (i < 0 || i >= NW4C_VOICES_MAX) {
        return;
    }
    EchoVoice* e = &sEcho[i];
    e->on = 0;
    __sync_synchronize();
    e->wave = *wave;
    e->channel = channel;
    e->left = 0.0f;
    e->right = 0.0f;
    e->rate = (float)wave->rate;
    e->paused = 0;
    __sync_synchronize();
    e->serial = e->serial + 1;
    e->on = 1;
}

void nw4cEchoSet(int i, float left, float right, float rate) {
    if (i >= 0 && i < NW4C_VOICES_MAX) {
        sEcho[i].left = left;
        sEcho[i].right = right;
        sEcho[i].rate = rate;
    }
}

void nw4cEchoStop(int i) {
    if (i >= 0 && i < NW4C_VOICES_MAX) {
        sEcho[i].on = 0;
    }
}

void nw4cEchoPause(int i, int paused) {
    if (i >= 0 && i < NW4C_VOICES_MAX) {
        sEcho[i].paused = (uint8_t)(paused != 0);
    }
}

// The next sample of the wave, as host/voice.c's DSP plays it: DSP-ADPCM in 8-byte frames of 14
// samples (the predictor/scale byte, then 7 bytes of nibbles), the loop restarting with the
// context stored for the loop start.
static int decodeNext(EchoVoice* e) {
    const Nw4cWave* w = &e->wave;
    int i = e->decoded;
    if (i >= (int)w->loopEnd) {
        if (!w->loop) {
            e->ended = 1;
            return 0;
        }
        i = (int)w->loopStart;
        if (w->encoding == NW4C_DSPADPCM) {
            e->hist1 = w->adpcm[e->channel][20];
            e->hist2 = w->adpcm[e->channel][21];
        }
    }
    int s = 0;
    if (w->encoding == NW4C_DSPADPCM) {
        const uint8_t* frame = w->data[e->channel] + (i / 14) * 8;
        int ps = frame[0], n = i % 14;
        int nibble = (frame[1 + n / 2] >> (n & 1 ? 0 : 4)) & 0xF;
        if (nibble >= 8) {
            nibble -= 16;
        }
        const int16_t* c = w->adpcm[e->channel];
        int c1 = c[(ps >> 4) * 2], c2 = c[(ps >> 4) * 2 + 1];
        s = (((nibble * (1 << (ps & 0xF))) << 11) + 1024 + c1 * e->hist1 + c2 * e->hist2) >> 11;
        s = s < -32768 ? -32768 : s > 32767 ? 32767 : s;
        e->hist2 = e->hist1;
        e->hist1 = s;
    } else if (w->encoding == NW4C_PCM16) {
        s = ((const int16_t*)w->data[e->channel])[i];
    } else {
        s = (int8_t)w->data[e->channel][i] * 256;
    }
    e->decoded = i + 1;
    return s;
}

int nw4cEchoMix(int32_t* left, int32_t* right, int samples, int outRate, float scale) {
    int mixed = 0;
    for (int i = 0; i < NW4C_VOICES_MAX; i++) {
        EchoVoice* e = &sEcho[i];
        if (!e->on) {
            continue;
        }
        __sync_synchronize();
        if (e->seen != e->serial) {
            e->seen = e->serial;
            e->ended = 0;
            e->pos = 2.0;  // the first two samples are decoded first
            e->decoded = 0;
            e->last[0] = e->last[1] = 0;
            e->hist1 = e->hist2 = 0;
            if (e->wave.encoding == NW4C_DSPADPCM) {
                e->hist1 = e->wave.adpcm[e->channel][17];
                e->hist2 = e->wave.adpcm[e->channel][18];
            }
        }
        if (e->ended || e->paused) {
            continue;
        }
        const float gl = e->left * scale, gr = e->right * scale;
        const double step = (double)e->rate / (double)outRate;
        const int silent = gl == 0.0f && gr == 0.0f;
        if (silent && e->decoded > 0) {
            // No send: the position only moves on (most voices). Decoding resumes from there,
            // the ADPCM history a little stale for a few samples if a send comes later.
            double ahead = e->pos + step * samples;
            int whole = (int)ahead;
            e->pos = ahead - whole;
            int at = e->decoded + whole;
            const Nw4cWave* w = &e->wave;
            if (at >= (int)w->loopEnd) {
                if (!w->loop || w->loopEnd <= w->loopStart) {
                    e->ended = 1;
                    continue;
                }
                at = (int)w->loopStart + (at - (int)w->loopStart) % (int)(w->loopEnd - w->loopStart);
            }
            e->decoded = at;
            continue;
        }
        for (int f = 0; f < samples; f++) {
            while (e->pos >= 1.0) {
                e->last[0] = e->last[1];
                e->last[1] = (int16_t)decodeNext(e);
                e->pos -= 1.0;
                if (e->ended) {
                    break;
                }
            }
            if (e->ended) {
                break;
            }
            float x = (float)e->last[0] + ((float)e->last[1] - (float)e->last[0]) * (float)e->pos;
            left[f] += (int32_t)(x * gl);
            right[f] += (int32_t)(x * gr);
            e->pos += step;
        }
        mixed += !silent;
    }
    return mixed;
}
