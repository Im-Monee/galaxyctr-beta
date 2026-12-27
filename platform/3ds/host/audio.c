// Audio output through the 3DS DSP (ndsp), for the emulated Wii audio interface (rvl/ai.cpp).
//
// One stereo PCM16 channel plays the game's buffers from a few slots in linear memory. When
// the DSP has finished a slot, HOST_IRQ_AUDIO is raised: the game side then queues the next
// buffer (hostAudioQueue) and lets the game prepare the one after, like the Wii's AI DMA
// interrupt. The ndsp callback only checks the slots; game memory is read on the game side.
//
// ndsp needs the DSP firmware, sdmc:/3ds/dspfirm.cdc (dumped on the console with DSP1).
// Without it the game runs silently.

#include "host.h"

#include <3ds.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// ##############################################################################################
// # Output slots                                                                               #
// #                                                                                            #
// # Three buffers in linear memory, where the DSP can read them. The game's mixed audio        #
// # arrives one buffer at a time (the Wii AI's DMA, rvl/ai.cpp): each goes into a free slot,   #
// # and the DSP plays the slots in order.                                                      #
// ##############################################################################################
#define SLOTS 3
#define SLOT_FRAMES 2048  // stereo frames per slot (the game sends 560 at 32 kHz)

static bool sReady;
static s16* sSlotData[SLOTS];
static ndspWaveBuf sSlots[SLOTS];
static unsigned long sQueued, sPeak;
// Frames of silence each slot holds from its start on, already flushed for the DSP (light mode).
static unsigned long sSlotSilence[SLOTS];

// Debug option audiodump=<seconds>: the output, as sdmc:/smg/audio.wav.
static FILE* sDump;
static unsigned long sDumpFrames, sDumpLimit, sDumpRate;

static void writeWavHeader(FILE* file, unsigned long frames, unsigned long rate) {
    unsigned long bytes = frames * 4;
    u32 header[11] = {
        0x46464952, 36 + bytes, 0x45564157, 0x20746D66, 16, 0x00020001, rate, rate * 4, 0x00100004, 0x61746164, bytes,
    };
    fseek(file, 0, SEEK_SET);
    fwrite(header, sizeof(header), 1, file);
}

// ##############################################################################################
// # Louder on the speakers                                                                     #
// #                                                                                            #
// # The Wii mixes for a TV: in the CIA 0.23.11 log the loudest sample of each 5 seconds was    #
// # about a third of full scale (median 11239). The 3DS's small speakers play no bass, so the  #
// # music and Mario's footsteps sound much quieter on them than in headphones (owner and a     #
// # tester, 25-26 Nov 2026). With no headphones in, the output goes through:                   #
// #   1. a high-pass filter at 120 Hz (Butterworth, 2nd order): the bass the speakers cannot   #
// #      play, which only takes up room before clipping;                                       #
// #   2. a gain of kSpeakerGain;                                                               #
// #   3. a limiter: a sample over kLimit lowers the gain at once to fit, and the gain comes     #
// #      back up over about kReleaseSeconds, so loud sounds are turned down instead of clipped. #
// # With headphones the Wii's mix plays untouched. The headphones are checked about once a     #
// # second (DSP_GetHeadphoneStatus).                                                           #
// ##############################################################################################
static const float kSpeakerGain = 2.0f;  // +6 dB
static const float kHighPassHz = 120.0f;
static const float kLimit = 30000.0f;
static const float kReleaseSeconds = 0.15f;

static bool sSpeakers = true;
static float sB0, sB1, sB2, sA1, sA2;  // the high-pass filter, normalised biquad coefficients
static float sHistory[2][4];          // per channel: x[n-1], x[n-2], y[n-1], y[n-2]
static float sLimiterGain = 1.0f, sRelease, sLowestGain = 1.0f;
static unsigned long sInPeak;

static void speakerSetup(unsigned long rate) {
    float w = 2.0f * 3.14159265f * kHighPassHz / (float)rate;
    float cosw = cosf(w), alpha = sinf(w) / (2.0f * 0.70710678f);
    float a0 = 1.0f + alpha;
    sB0 = (1.0f + cosw) / 2.0f / a0;
    sB1 = -(1.0f + cosw) / a0;
    sB2 = sB0;
    sA1 = -2.0f * cosw / a0;
    sA2 = (1.0f - alpha) / a0;
    sRelease = 1.0f - expf(-1.0f / (kReleaseSeconds * (float)rate));
    memset(sHistory, 0, sizeof(sHistory));
    sLimiterGain = 1.0f;
}

static void checkHeadphones(void) {
    bool inserted = false;
    if (R_SUCCEEDED(DSP_GetHeadphoneStatus(&inserted)) && sSpeakers == inserted) {
        sSpeakers = !inserted;
        memset(sHistory, 0, sizeof(sHistory));
        sLimiterGain = 1.0f;
        hostLog("audio: %s\n", sSpeakers ? "speakers, high-pass and louder" : "headphones, the Wii's mix");
    }
}

// ##############################################################################################
// # One buffer through the speaker chain                                                       #
// #                                                                                            #
// # speakerBlock swaps the Wii's right-left frames to left-right, filters, amplifies and       #
// # limits them, and keeps the loudest input and output samples for the log. The build uses    #
// # -fno-strict-aliasing, so a version that kept the filter state in the globals reloaded and  #
// # stored it at every sample (about 0.3 ms a loop in the Observatory, CIA 0.25.1 log). Here   #
// # the state lives in locals for the whole buffer: the same operations in the same order, so  #
// # the output is the same bit for bit.                                                        #
// #   - No clamp to 16 bits: after the limiter |l * gain| <= loud * gain <= kLimit (30000).    #
// #   - The gain only rises between limits (release with gain <= 1), so its lowest value       #
// #     since the last log is checked at the first frame of a buffer and after each limit.     #
// ##############################################################################################
static void speakerBlock(s16* out, const s16* in, unsigned long frames) {
    const float b0 = sB0, b1 = sB1, b2 = sB2, a1 = sA1, a2 = sA2, release = sRelease;
    float lx1 = sHistory[0][0], lx2 = sHistory[0][1], ly1 = sHistory[0][2], ly2 = sHistory[0][3];
    float rx1 = sHistory[1][0], rx2 = sHistory[1][1], ry1 = sHistory[1][2], ry2 = sHistory[1][3];
    float gain = sLimiterGain, lowest = sLowestGain;
    unsigned long inPeak = sInPeak, peak = sPeak;
    for (unsigned long i = 0; i < frames; i++) {
        s16 right = in[i * 2], left = in[i * 2 + 1];
        unsigned long inL = left < 0 ? -left : left, inR = right < 0 ? -right : right;
        if (inL > inPeak) {
            inPeak = inL;
        }
        if (inR > inPeak) {
            inPeak = inR;
        }

        float xl = (float)left, xr = (float)right;
        float yl = b0 * xl + b1 * lx1 + b2 * lx2 - a1 * ly1 - a2 * ly2;
        float yr = b0 * xr + b1 * rx1 + b2 * rx2 - a1 * ry1 - a2 * ry2;
        lx2 = lx1, lx1 = xl, ly2 = ly1, ly1 = yl;
        rx2 = rx1, rx1 = xr, ry2 = ry1, ry1 = yr;
        float l = yl * kSpeakerGain, r = yr * kSpeakerGain;

        float loud = fabsf(l) > fabsf(r) ? fabsf(l) : fabsf(r);
        gain += (1.0f - gain) * release;
        if (loud * gain > kLimit) {
            gain = kLimit / loud;
            if (gain < lowest) {
                lowest = gain;
            }
        } else if (i == 0 && gain < lowest) {
            lowest = gain;
        }

        s16 outL = (s16)(int)(l * gain), outR = (s16)(int)(r * gain);
        out[i * 2] = outL;
        out[i * 2 + 1] = outR;
        unsigned long pl = outL < 0 ? -outL : outL, pr = outR < 0 ? -outR : outR;
        if (pl > peak) {
            peak = pl;
        }
        if (pr > peak) {
            peak = pr;
        }
    }
    sHistory[0][0] = lx1, sHistory[0][1] = lx2, sHistory[0][2] = ly1, sHistory[0][3] = ly2;
    sHistory[1][0] = rx1, sHistory[1][1] = rx2, sHistory[1][2] = ry1, sHistory[1][3] = ry2;
    sLimiterGain = gain, sLowestGain = lowest;
    sInPeak = inPeak, sPeak = peak;
}

// ##############################################################################################
// # The DSP's callback                                                                         #
// #                                                                                            #
// # ndsp calls frameCallback on its own thread after every audio frame. It reads only the      #
// # slots' status: when one is free it raises HOST_IRQ_AUDIO, and the game side (ai.cpp, at    #
// # its next interrupt point) sends the next buffer. Game memory is never read here.           #
// ##############################################################################################
static bool slotFree(int i) {
    return sSlots[i].status == NDSP_WBUF_FREE || sSlots[i].status == NDSP_WBUF_DONE;
}

static void frameCallback(void* data) {
    (void)data;
    hostStreamFrame();  // the NW4C music channels (stream.c)
    hostVoiceFrame();   // the NW4C DSP voices' queued calls (voice.c)
    for (int i = 0; i < SLOTS; i++) {
        if (slotFree(i)) {
            hostInterruptRaise(HOST_IRQ_AUDIO);
            return;
        }
    }
}

// ##############################################################################################
// # Starting and stopping the output                                                           #
// #                                                                                            #
// # hostAudioStart starts ndsp (which needs the console's DSP firmware), allocates the slots   #
// # once and sets one stereo PCM16 channel to the game's rate (32 kHz). With the debug option  #
// # audiodump the output is also written to sdmc:/smg/audio.wav.                               #
// ##############################################################################################
int hostAudioActive(void) {
    return sReady ? 1 : 0;
}

float hostAudioOutputGain(void) {
    return sSpeakers ? kSpeakerGain : 1.0f;
}

int hostAudioStart(unsigned long rate) {
    if (!sReady) {
        Result rc = ndspInit();
        if (R_FAILED(rc)) {
            hostLog("audio: ndspInit failed 0x%08lX (sdmc:/3ds/dspfirm.cdc missing?), no sound\n", (unsigned long)rc);
            return 0;
        }
        for (int i = 0; i < SLOTS; i++) {
            sSlotData[i] = linearAlloc(SLOT_FRAMES * 4);
            if (sSlotData[i] == NULL) {
                hostLog("audio: no linear memory for the output, no sound\n");
                ndspExit();
                return 0;
            }
            memset(&sSlots[i], 0, sizeof(sSlots[i]));
            sSlots[i].data_vaddr = sSlotData[i];
            sSlots[i].status = NDSP_WBUF_FREE;
        }
        // The console's sound setting, as 3DS games follow it: surround is the DSP's virtual
        // surround for the speakers and headphones (system.c, hostGetSoundMode).
        static const ndspOutputMode kModes[] = {NDSP_OUTPUT_MONO, NDSP_OUTPUT_STEREO, NDSP_OUTPUT_SURROUND};
        static const char* const kNames[] = {"mono", "stereo", "surround"};
        int mode = hostGetSoundMode();
        ndspSetOutputMode(kModes[mode]);
        hostLog("audio: console sound setting %s\n", kNames[mode]);
        ndspSetCallback(frameCallback, NULL);
        sReady = true;
    }

    ndspChnReset(0);
    ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
    ndspChnSetRate(0, (float)rate);
    ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
    float mix[12] = {1.0f, 1.0f};
    ndspChnSetMix(0, mix);
    speakerSetup(rate);
    checkHeadphones();
    for (int i = 0; i < SLOTS; i++) {
        sSlots[i].status = NDSP_WBUF_FREE;
    }

    sDumpLimit = hostDebugAudioDump() * rate;
    sDumpRate = rate;
    if (sDumpLimit != 0 && sDump == NULL) {
        sDump = fopen("sdmc:/smg/audio.wav", "wb");
        if (sDump != NULL) {
            writeWavHeader(sDump, 0, rate);
        }
    }
    hostLog("audio: output started, %lu Hz\n", rate);
    return 1;
}

void hostAudioShutdown(void) {
    if (sReady) {
        ndspSetCallback(NULL, NULL);
        ndspExit();  // joins the ndsp thread
        sReady = false;
    }
}

// ##############################################################################################
// # Queueing the game's buffers                                                                #
// #                                                                                            #
// # A buffer of the game into the first free slot: its samples swapped from the Wii's          #
// # right-left order to ndsp's left-right, the cache flushed so the DSP reads them, then       #
// # queued. On the speakers the buffer goes through speakerBlock first. The loudest sample of  #
// # the last few seconds goes to the log, as the game mixed it (peak: 32767 or 32768 means the #
// # mix was clipped) and as played (played peak), with the limiter's lowest gain.              #
// ##############################################################################################
int hostAudioSlotFree(void) {
    if (!sReady) {
        return 0;
    }
    for (int i = 0; i < SLOTS; i++) {
        if (slotFree(i)) {
            return 1;
        }
    }
    return 0;
}

static bool isSilent(const short* samples, unsigned long frames) {
    for (unsigned long i = 0; i < frames * 2; i++) {
        if (samples[i] != 0) {
            return false;
        }
    }
    return true;
}

// Wii AI buffers are interleaved right, left (the DSP's left block is copied second, see
// JASDriver::readDspBuffer); ndsp wants left, right.
void hostAudioQueue(const short* pSamples, unsigned long frames) {
    int slot = -1;
    for (int i = 0; i < SLOTS && slot < 0; i++) {
        if (slotFree(i)) {
            slot = i;
        }
    }
    if (slot < 0) {
        return;
    }
    if (frames > SLOT_FRAMES) {
        frames = SLOT_FRAMES;
    }

    if (sQueued % 60 == 0) {  // about once a second
        checkHeadphones();
    }
    s16* out = sSlotData[slot];
    // In light mode this buffer is silent but for the movies: a slot that holds silence plays
    // again as it is, with no copy and no DSP_FlushDataCache (a request to a system module).
    const bool silent = OLD3DS_LIGHT_MODE() && sDump == NULL && isSilent(pSamples, frames);
    const bool ready = silent && sSlotSilence[slot] >= frames;
    sSlotSilence[slot] = ready ? sSlotSilence[slot] : silent ? frames : 0;
    // Old 3DS: no speaker chain, for speed. This buffer has no echo there (rvl/dsp.cpp), only
    // the movies' sound, which plays as with headphones.
    if (sSpeakers && !OLD3DS_LIGHT_MODE()) {
        speakerBlock(out, pSamples, frames);
    } else if (!ready) {
        unsigned long peak = sPeak, inPeak = sInPeak;
        for (unsigned long i = 0; i < frames; i++) {
            s16 right = pSamples[i * 2], left = pSamples[i * 2 + 1];
            out[i * 2] = left;
            out[i * 2 + 1] = right;
            unsigned long l = left < 0 ? -left : left, r = right < 0 ? -right : right;
            if (l > peak) {
                peak = l;
            }
            if (r > peak) {
                peak = r;
            }
        }
        // With headphones the samples play untouched: the game's peak is the played one.
        sPeak = peak;
        sInPeak = inPeak > peak ? inPeak : peak;
    }
    if (!ready) {
        DSP_FlushDataCache(out, frames * 4);
    }
    sSlots[slot].nsamples = frames;
    ndspChnWaveBufAdd(0, &sSlots[slot]);

    if (sDump != NULL) {
        fwrite(out, 4, frames, sDump);
        sDumpFrames += frames;
        if (sDumpFrames >= sDumpLimit) {
            writeWavHeader(sDump, sDumpFrames, sDumpRate);
            fclose(sDump);
            sDump = NULL;
            hostLog("audio: %lu frames written to sdmc:/smg/audio.wav\n", sDumpFrames);
        }
    }

    // About every 5 seconds at 32 kHz.
    if (++sQueued % 300 == 0) {
        hostLog("audio: %lu buffers queued, peak %lu, played peak %lu, %s, limiter down to x%.2f\n", sQueued, sInPeak,
                sPeak, sSpeakers ? "speakers" : "headphones", (double)sLowestGain);
        sPeak = sInPeak = 0;
        sLowestGain = 1.0f;
    }
}
