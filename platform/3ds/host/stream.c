// Streamed music from NW4C stream files (.bcstm) through the 3DS DSP's own ADPCM channels.
//
// The game's stream code (platform/3ds/snd/JASAramStream.cpp) opens a stream here by path, then
// starts, pauses, stops it and sets each channel's volume, pan and the pitch. Every channel of
// the stream plays on its own ndsp channel in DSP-ADPCM, the format of the files, so the CPU
// neither decodes nor mixes the music. A thread opens the files and reads their blocks from the
// SD card ahead of the DSP: the game never waits for the card. The position and the loop count
// go back to the game for its rhythm sync.
//
// Layout of a .bcstm, as checked on the converted files (_workspace/tools/nw4c/bcstm_check.py):
// the INFO block (stream info, channel ADPCM coefficients and loop context), the SEEK block (the
// ADPCM history at the start of every block of every channel) and the DATA block (blocks of
// 8 KB, 14336 samples, interleaved channel by channel; the last block is shorter). The loop
// start is block aligned in these files, so a loop is just the next block to read.

#include "host.h"

#include <3ds.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ##############################################################################################
// # Sizes                                                                                      #
// #                                                                                            #
// # The game plays at most two streams at once (JAUStreamStaticAramMgr_<2>), a fading one      #
// # included: its JASAramStream closes the slot before it reports the end. SMG's streams have  #
// # 2 or 4 channels. Each slot has its own ndsp channels (16 to 23; 1 to 15 are the sound      #
// # effects' voices, voice.c) and a ring of blocks in linear memory, allocated at startup      #
// # before the texture cache fragments that memory.                                            #
// #                                                                                            #
// # The channels a slot does not use are lent to the voices (voice.c): sHeld has a bit for     #
// # each ndsp channel a stream holds. A slot holds all 4 from the moment it is reserved, and   #
// # lets go of the ones past the stream's channel count once the header is read. Before it     #
// # sets up its channels, openStream waits for a whole DSP frame to pass, so the voices (run   #
// # in the same ndsp callback, after hostStreamFrame) have seen the bits and left them.        #
// ##############################################################################################
#define STREAM_SLOTS 2
#define STREAM_CHANNELS 4
#define STREAM_RING 4                // blocks read ahead per channel (about 1.8 s of music)
#define STREAM_BLOCK_MAX 8192        // bytes of one channel's block
#define STREAM_FIRST_NDSP_CHANNEL 16 // channel 0 is the game's mixed output (audio.c)

enum {
    STATE_FREE,
    STATE_OPENING,   // reserved: the stream thread opens the file and reads its header
    STATE_OPEN,      // header read, blocks being read ahead, channels paused
    STATE_PLAYING,
    STATE_STOPPING,  // fading out
    STATE_FINISHED,  // nothing more to play: the game side closes it
    STATE_FAILED,    // the file could not be opened: the game side closes it
};

typedef struct {
    int state;
    FILE* file;
    char path[160], name[48];
    u32 heldFrame;  // sFrames when its channels were taken from the voices

    // From the file.
    int channels;
    unsigned rate;
    int loop;
    unsigned loopStart, sampleCount;
    unsigned blockCount, blockSize, blockSamples, lastBlockSamples, lastBlockPadded;
    unsigned long dataOffset;  // file offset of block 0, channel 0
    s16* seek;                 // [block][channel] = yn1, yn2
    u16 coefs[STREAM_CHANNELS][16];

    // Read-ahead ring: entry r holds one block of every channel, channel c at c * stride.
    u8* ring[STREAM_RING];
    ndspWaveBuf bufs[STREAM_RING][STREAM_CHANNELS];
    ndspAdpcmData ctx[STREAM_RING][STREAM_CHANNELS];
    unsigned ringStart[STREAM_RING];  // stream sample of the entry's first sample
    unsigned ringLoops[STREAM_RING];  // loops completed when the entry starts
    int ringUsed[STREAM_RING];
    unsigned nextBlock, queuedLoops;
    int endQueued;  // a non-looping stream's last block is queued
    int primed;     // the ring was filled once (the game may start the stream)

    // Requests from the game, applied by the stream thread or the ndsp callback.
    int startRequested, cancelled, paused, pauseApplied;
    unsigned fadeFrames;
    float fade;
    float volume[STREAM_CHANNELS], pan[STREAM_CHANNELS], pitch;
    float appliedL[STREAM_CHANNELS], appliedR[STREAM_CHANNELS], appliedPitch;

    // Reported to the game.
    unsigned position, loops;
} Stream;

static Stream sStreams[STREAM_SLOTS];
// For the slots, between the game, the stream thread and the ndsp callback. The stream thread
// lets go of it while it reads the card, so the game's calls do not wait for that.
static LightLock sLock;
static LightEvent sWake;
static bool sReady;
static volatile bool sQuit;
static Thread sThread;

static volatile u32 sHeld;    // ndsp channels the streams hold (bit n: channel n)
static volatile u32 sFrames;  // ndsp callbacks started (hostStreamFrame)

static int ndspChannel(int slot, int channel) {
    return STREAM_FIRST_NDSP_CHANNEL + slot * STREAM_CHANNELS + channel;
}

// The bits of a slot's first n channels.
static u32 slotBits(int slot, int n) {
    return ((1u << n) - 1) << ndspChannel(slot, 0);
}

int hostStreamHoldsChannel(int channel) {
    return (sHeld >> channel) & 1;
}

static u16 rd16(const u8* p) {
    return (u16)(p[0] | p[1] << 8);
}

static u32 rd32(const u8* p) {
    return (u32)(p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24);
}

// ##############################################################################################
// # Opening a stream                                                                           #
// #                                                                                            #
// # hostStreamOpen, on the game's side, only reserves a slot. The stream thread reads the      #
// # header, the INFO block (stream values, then each channel's coefficients) and the whole     #
// # SEEK block, sets the slot's ndsp channels to ADPCM, paused, and then fills the ring.       #
// ##############################################################################################
static int readAt(FILE* file, unsigned long offset, void* dst, unsigned long size) {
    return fseek(file, (long)offset, SEEK_SET) == 0 && fread(dst, 1, size, file) == size;
}

static int parseStream(Stream* s) {
    u8 head[0x40];
    if (!readAt(s->file, 0, head, sizeof(head)) || memcmp(head, "CSTM", 4) != 0) {
        return 0;
    }
    unsigned long info = 0, infoSize = 0, seek = 0, seekSize = 0, data = 0;
    unsigned blocks = rd16(head + 0x10);
    for (unsigned i = 0; i < blocks && i < 4; i++) {
        const u8* ref = head + 0x14 + i * 12;
        switch (rd16(ref)) {
        case 0x4000: info = rd32(ref + 4); infoSize = rd32(ref + 8); break;
        case 0x4001: seek = rd32(ref + 4); seekSize = rd32(ref + 8); break;
        case 0x4002: data = rd32(ref + 4); break;
        }
    }
    if (info == 0 || seek == 0 || data == 0 || infoSize > 0x4000) {
        return 0;
    }

    u8* in = malloc(infoSize);
    if (in == NULL || !readAt(s->file, info, in, infoSize)) {
        free(in);
        return 0;
    }
    const u8* body = in + 8;
    const u8* si = body + rd32(body + 4);
    int ok = si[0] == 2;  // DSP-ADPCM
    s->loop = si[1];
    s->channels = si[2];
    s->rate = rd32(si + 4);
    s->loopStart = rd32(si + 8);
    s->sampleCount = rd32(si + 12);
    s->blockCount = rd32(si + 16);
    s->blockSize = rd32(si + 20);
    s->blockSamples = rd32(si + 24);
    s->lastBlockSamples = rd32(si + 32);
    s->lastBlockPadded = rd32(si + 36);
    s->dataOffset = data + 8 + rd32(si + 0x34);
    ok = ok && s->channels >= 1 && s->channels <= STREAM_CHANNELS && s->blockSize <= STREAM_BLOCK_MAX && s->blockCount > 0 &&
         s->blockSamples > 0;
    if (ok) {
        const u8* table = body + rd32(body + 20);  // channel info reference table
        for (int c = 0; c < s->channels; c++) {
            const u8* ch = table + rd32(table + 8 + c * 8);
            const u8* adpcm = ch + rd32(ch + 4);
            for (int k = 0; k < 16; k++) {
                s->coefs[c][k] = rd16(adpcm + k * 2);
            }
        }
    }
    free(in);
    if (!ok) {
        return 0;
    }
    if (s->loop && s->loopStart % s->blockSamples != 0) {
        hostLog("stream: %s loop start %u is not block aligned, looping from its block\n", s->name, s->loopStart);
    }

    unsigned long seekBytes = (unsigned long)s->blockCount * s->channels * 4;
    if (seekSize < seekBytes + 8) {
        return 0;
    }
    s->seek = malloc(seekBytes);
    return s->seek != NULL && readAt(s->file, seek + 8, s->seek, seekBytes);
}

// Opens a reserved slot's file, without sLock: until it is STATE_OPEN the slot is the stream
// thread's alone, but for the game's requests.
static int openStream(Stream* s, int slot) {
    s->file = hostFileOpenUnbuffered(s->path);
    if (s->file == NULL || !parseStream(s)) {
        hostLog("stream: cannot read %s (%s)\n", s->path, s->name);
        s->channels = 0;
        return 0;
    }

    // A callback that started before the slot's bits were set may still be running a voice on
    // these channels: wait for the next one to start (one DSP frame, 4.9 ms, usually long gone
    // while the file was read). The limit only counts if ndsp stops calling back, and then no
    // voice runs either.
    for (int ms = 0; (int32_t)(sFrames - s->heldFrame) < 1 && ms < 50; ms++) {
        svcSleepThread(1000000);
    }

    for (int c = 0; c < s->channels; c++) {
        int ch = ndspChannel(slot, c);
        ndspChnWaveBufClear(ch);  // a borrowed voice's buffers (voice.c)
        ndspChnReset(ch);
        ndspChnSetInterp(ch, NDSP_INTERP_POLYPHASE);
        ndspChnSetFormat(ch, NDSP_FORMAT_MONO_ADPCM);
        ndspChnSetAdpcmCoefs(ch, s->coefs[c]);
        ndspChnSetRate(ch, (float)s->rate);
        float mix[12] = {0};
        ndspChnSetMix(ch, mix);
        ndspChnSetPaused(ch, true);
    }
    hostLog("stream: %s open (%d channels, %u Hz, %u blocks, loop %s %u-%u)\n", s->name,
            s->channels, s->rate, s->blockCount, s->loop ? "on" : "off", s->loopStart,
            s->sampleCount);
    return 1;
}

int hostStreamOpen(const char* path, const char* name) {
    if (!sReady || !hostAudioActive()) {
        return -1;
    }
    LightLock_Lock(&sLock);
    int slot = -1;
    for (int i = 0; i < STREAM_SLOTS && slot < 0; i++) {
        if (sStreams[i].state == STATE_FREE) {
            slot = i;
        }
    }
    if (slot < 0) {
        LightLock_Unlock(&sLock);
        hostLog("stream: no free slot for %s\n", name);
        return -1;
    }
    Stream* s = &sStreams[slot];
    u8* ring[STREAM_RING];
    memcpy(ring, s->ring, sizeof(ring));
    memset(s, 0, sizeof(*s));
    memcpy(s->ring, ring, sizeof(ring));
    snprintf(s->path, sizeof(s->path), "%s", path);
    snprintf(s->name, sizeof(s->name), "%s", name);
    s->pitch = 1.0f;
    s->fade = 1.0f;
    for (int c = 0; c < STREAM_CHANNELS; c++) {
        s->volume[c] = 1.0f;
        s->pan[c] = 0.5f;
        s->appliedL[c] = s->appliedR[c] = -1.0f;
    }
    s->appliedPitch = -1.0f;
    sHeld |= slotBits(slot, STREAM_CHANNELS);
    __sync_synchronize();
    s->heldFrame = sFrames;
    s->state = STATE_OPENING;
    LightLock_Unlock(&sLock);
    LightEvent_Signal(&sWake);
    return slot;
}

// ##############################################################################################
// # Reading ahead                                                                              #
// #                                                                                            #
// # One block of every channel per ring entry, read with a single fread straight into linear  #
// # memory. Each channel's buffer carries its ADPCM context: the predictor byte that starts    #
// # the block and the two history samples from the SEEK block, so every block decodes on its   #
// # own, including the one a loop jumps back to.                                               #
// ##############################################################################################
static int entryFree(Stream* s, int slot, int r) {
    if (!s->ringUsed[r]) {
        return 1;
    }
    for (int c = 0; c < s->channels; c++) {
        u8 status = s->bufs[r][c].status;
        if (status != NDSP_WBUF_DONE && status != NDSP_WBUF_FREE) {
            return 0;
        }
    }
    (void)slot;
    return 1;
}

// With sLock held, but not while it reads: the state may have changed after it.
static void fillEntry(Stream* s, int slot, int r) {
    unsigned block = s->nextBlock;
    int last = block == s->blockCount - 1;
    unsigned stride = last ? s->lastBlockPadded : s->blockSize;
    unsigned samples = last ? s->lastBlockSamples : s->blockSamples;
    unsigned long offset = s->dataOffset + (unsigned long)block * s->blockSize * s->channels;
    LightLock_Unlock(&sLock);
    const int read = readAt(s->file, offset, s->ring[r], (unsigned long)stride * s->channels);
    if (read) {
        DSP_FlushDataCache(s->ring[r], stride * s->channels);
    } else {
        hostLog("stream: %s read failed at block %u, stream ends\n", s->name, block);
    }
    LightLock_Lock(&sLock);
    if (!read) {
        s->endQueued = 1;
        return;
    }
    s->ringStart[r] = block * s->blockSamples;
    s->ringLoops[r] = s->queuedLoops;
    s->ringUsed[r] = 1;
    for (int c = 0; c < s->channels; c++) {
        ndspAdpcmData* ctx = &s->ctx[r][c];
        u8* data = s->ring[r] + c * stride;
        ctx->index = data[0];
        ctx->history0 = s->seek[(block * s->channels + c) * 2];
        ctx->history1 = s->seek[(block * s->channels + c) * 2 + 1];
        ndspWaveBuf* buf = &s->bufs[r][c];
        memset(buf, 0, sizeof(*buf));
        buf->data_adpcm = data;
        buf->nsamples = samples;
        buf->adpcm_data = ctx;
        ndspChnWaveBufAdd(ndspChannel(slot, c), buf);
    }

    if (!last) {
        s->nextBlock = block + 1;
    } else if (s->loop) {
        s->nextBlock = s->loopStart / s->blockSamples;
        s->queuedLoops++;
    } else {
        s->endQueued = 1;
    }
}

// ##############################################################################################
// # Volume, pan, pitch and the fade                                                            #
// #                                                                                            #
// # JAudio's values: volume as a linear gain, pan 0 (left) to 1 (right) with 0.5 the centre,   #
// # pitch as a rate ratio. Mixed as JAudio mixes a stream's channels (JASChannel::updateMixer):#
// # the volume clamped to 1, a sine law for the pan, the channel level 0x2EE0 at half its 1.15 #
// # value, then the level JAudio's whole mix gets on the way out (the DSP level 3.6 and the    #
// # speakers' gain: rvlDspOutputLevel, hostAudioOutputGain). A channel's mix is set only when  #
// # it changes.                                                                                #
// ##############################################################################################
static void applyParams(Stream* s, int slot) {
    const float out = (0x2EE0 / 65536.0f) * rvlDspOutputLevel() * hostAudioOutputGain();
    for (int c = 0; c < s->channels; c++) {
        float pan = s->pan[c];
        pan = pan < 0.0f ? 0.0f : pan > 1.0f ? 1.0f : pan;
        float gain = s->volume[c] * s->fade;
        gain = gain < 0.0f ? 0.0f : gain > 1.0f ? 1.0f : gain;
        float l = gain * cosf(pan * 1.5707963f) * out, r = gain * sinf(pan * 1.5707963f) * out;
        if (fabsf(l - s->appliedL[c]) > 0.001f || fabsf(r - s->appliedR[c]) > 0.001f) {
            float mix[12] = {l, r};
            ndspChnSetMix(ndspChannel(slot, c), mix);
            s->appliedL[c] = l;
            s->appliedR[c] = r;
        }
    }
    if (fabsf(s->pitch - s->appliedPitch) > 0.0001f) {
        for (int c = 0; c < s->channels; c++) {
            ndspChnSetRate(ndspChannel(slot, c), (float)s->rate * s->pitch);
        }
        s->appliedPitch = s->pitch;
    }
}

static void updatePosition(Stream* s, int slot) {
    int ch = ndspChannel(slot, 0);
    u16 seq = ndspChnGetWaveBufSeq(ch);
    for (int r = 0; r < STREAM_RING; r++) {
        if (s->ringUsed[r] && s->bufs[r][0].sequence_id == seq && s->bufs[r][0].status == NDSP_WBUF_PLAYING) {
            s->position = s->ringStart[r] + ndspChnGetSamplePos(ch);
            s->loops = s->ringLoops[r];
            return;
        }
    }
}

static void stopChannels(Stream* s, int slot) {
    for (int c = 0; c < s->channels; c++) {
        ndspChnWaveBufClear(ndspChannel(slot, c));
    }
}

// ##############################################################################################
// # The stream thread                                                                          #
// #                                                                                            #
// # Woken after every DSP frame (hostStreamFrame) and by the game's requests. It opens the     #
// # files, refills the ring, applies the parameters and the fade, follows the position and     #
// # marks a stream finished when its channels have played everything. The SD reads happen      #
// # here, never on the game's threads. It alone finishes a stream, so the game side never      #
// # closes a file while it is being read.                                                      #
// ##############################################################################################
static void serviceStream(Stream* s, int slot) {
    if (s->state == STATE_FREE || s->state == STATE_FINISHED || s->state == STATE_FAILED) {
        return;
    }
    if (s->state == STATE_OPENING) {
        LightLock_Unlock(&sLock);
        const int open = openStream(s, slot);
        LightLock_Lock(&sLock);
        s->state = open ? STATE_OPEN : STATE_FAILED;
        if (!open) {
            return;
        }
        sHeld &= ~(slotBits(slot, STREAM_CHANNELS) & ~slotBits(slot, s->channels));
    }
    if (s->cancelled) {
        stopChannels(s, slot);
        s->state = STATE_FINISHED;
        return;
    }
    // One block a pass (a DSP frame wakes the thread again), so the other slot's fade goes on
    // while this one fills its ring.
    int filled = 1;
    for (int r = 0; r < STREAM_RING && !s->endQueued; r++) {
        if (entryFree(s, slot, r)) {
            filled = r == STREAM_RING - 1;
            fillEntry(s, slot, r);
            break;
        }
    }
    s->primed = s->primed || filled || s->endQueued;

    if (s->state == STATE_STOPPING) {
        float step = s->fadeFrames > 0 ? 1.0f / (float)s->fadeFrames : 1.0f;
        s->fade -= step;
        if (s->fade <= 0.0f) {
            s->fade = 0.0f;
            stopChannels(s, slot);
            s->state = STATE_FINISHED;
            return;
        }
    }
    applyParams(s, slot);
    if (s->state == STATE_PLAYING || s->state == STATE_STOPPING) {
        updatePosition(s, slot);
        if (s->endQueued && !ndspChnIsPlaying(ndspChannel(slot, 0))) {
            s->state = STATE_FINISHED;
        }
    }
}

static void streamThread(void* arg) {
    (void)arg;
    while (!sQuit) {
        LightEvent_Wait(&sWake);
        LightLock_Lock(&sLock);
        for (int i = 0; i < STREAM_SLOTS; i++) {
            serviceStream(&sStreams[i], i);
        }
        LightLock_Unlock(&sLock);
    }
}

// Called by audio.c's ndsp callback after every DSP frame, on the ndsp thread. Starting and
// pausing happen here so that all channels of a stream change in the same DSP frame and stay
// in step (a channel started one frame later would be 5 ms behind the others).
void hostStreamFrame(void) {
    if (!sReady) {
        return;
    }
    sFrames = sFrames + 1;
    __sync_synchronize();
    if (LightLock_TryLock(&sLock) == 0) {
        for (int i = 0; i < STREAM_SLOTS; i++) {
            Stream* s = &sStreams[i];
            if (s->state == STATE_FREE || s->state == STATE_OPENING) {
                continue;
            }
            int run = s->state == STATE_PLAYING || s->state == STATE_STOPPING;
            if (s->state == STATE_OPEN && s->startRequested && s->primed && !s->cancelled) {
                s->state = STATE_PLAYING;
                run = 1;
                s->pauseApplied = -1;
            }
            if (run && s->pauseApplied != s->paused) {
                for (int c = 0; c < s->channels; c++) {
                    ndspChnSetPaused(ndspChannel(i, c), s->paused != 0);
                }
                s->pauseApplied = s->paused;
            }
        }
        LightLock_Unlock(&sLock);
    }
    LightEvent_Signal(&sWake);
}

// ##############################################################################################
// # The game's side                                                                            #
// ##############################################################################################
int hostStreamInit(void) {
    if (sReady) {
        return 1;
    }
    LightLock_Init(&sLock);
    LightEvent_Init(&sWake, RESET_ONESHOT);
    for (int i = 0; i < STREAM_SLOTS; i++) {
        for (int r = 0; r < STREAM_RING; r++) {
            sStreams[i].ring[r] = linearAlloc(STREAM_BLOCK_MAX * STREAM_CHANNELS);
            if (sStreams[i].ring[r] == NULL) {
                hostLog("stream: no linear memory for the read-ahead, no streamed music\n");
                return 0;
            }
        }
    }
    // Above the game's threads (0x30) so the read-ahead keeps up, on the game's core: it mostly
    // waits on the SD card.
    sThread = threadCreate(streamThread, NULL, 0x4000, 0x2E, 0, false);
    if (sThread == NULL) {
        hostLog("stream: thread refused, no streamed music\n");
        return 0;
    }
    sReady = true;
    hostLog("stream: ready, %d slots on ndsp channels %d-%d\n", STREAM_SLOTS, STREAM_FIRST_NDSP_CHANNEL,
            STREAM_FIRST_NDSP_CHANNEL + STREAM_SLOTS * STREAM_CHANNELS - 1);
    return 1;
}

void hostStreamShutdown(void) {
    if (!sReady) {
        return;
    }
    sQuit = true;
    LightEvent_Signal(&sWake);
    threadJoin(sThread, U64_MAX);
    threadFree(sThread);
    sReady = false;
}

void hostStreamStart(int id) {
    LightLock_Lock(&sLock);
    sStreams[id].startRequested = 1;
    LightLock_Unlock(&sLock);
}

void hostStreamPause(int id, int paused) {
    LightLock_Lock(&sLock);
    sStreams[id].paused = paused;
    LightLock_Unlock(&sLock);
}

void hostStreamStop(int id, unsigned fadeFrames) {
    LightLock_Lock(&sLock);
    Stream* s = &sStreams[id];
    if (s->state == STATE_OPENING || s->state == STATE_OPEN) {
        s->cancelled = 1;
    } else if (s->state == STATE_PLAYING) {
        s->fadeFrames = fadeFrames;
        s->state = STATE_STOPPING;
    }
    LightLock_Unlock(&sLock);
    LightEvent_Signal(&sWake);
}

void hostStreamSetParams(int id, int channel, float volume, float pan, float pitch) {
    Stream* s = &sStreams[id];
    if (channel < STREAM_CHANNELS) {
        s->volume[channel] = volume;
        s->pan[channel] = pan;
    }
    s->pitch = pitch;
}

int hostStreamStatus(int id, unsigned* pPosition, unsigned* pLoops) {
    Stream* s = &sStreams[id];
    *pPosition = s->position;
    *pLoops = s->loops;
    if (s->state == STATE_FINISHED || s->state == STATE_FAILED) {
        return s->state == STATE_FINISHED ? HOST_STREAM_FINISHED : HOST_STREAM_FAILED;
    }
    return s->primed ? HOST_STREAM_READY : HOST_STREAM_LOADING;
}

void hostStreamClose(int id) {
    LightLock_Lock(&sLock);
    Stream* s = &sStreams[id];
    stopChannels(s, id);
    for (int c = 0; c < s->channels; c++) {
        ndspChnReset(ndspChannel(id, c));
    }
    if (s->file != NULL) {
        fclose(s->file);
    }
    free(s->seek);
    s->file = NULL;
    s->seek = NULL;
    s->state = STATE_FREE;
    sHeld &= ~slotBits(id, STREAM_CHANNELS);
    LightLock_Unlock(&sLock);
}
