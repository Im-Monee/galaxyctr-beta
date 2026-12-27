// ##############################################################################################
// # Stand-in for the Wii's audio DSP                                                           #
// #                                                                                            #
// # JAudio2 boots a DSP program and talks to it through two mailboxes. The 3DS has no such     #
// # DSP, so this answers the protocol and does what is left of the DSP program's work on the   #
// # CPU.                                                                                       #
// #                                                                                            #
// # Booting a task immediately runs its init callback. DSPSendCommands2 (JAudio2/dsptask.cpp)  #
// # sends the number of mails, then the command mails; once a whole command has arrived, the   #
// # DSP replies 0xF355xxxx, where xxxx is the top half of the first command mail, and calls    #
// # the task's request callback. Frame sync commands reply 0xF355FF00 instead ("frame done").  #
// # The 2-channel frame sync (DsyncFrame2ch: 0x82, subframes, mixer level; left buffer; right  #
// # buffer) fills the two buffers, subframes * 80 samples each, which JASDriver::readDspBuffer #
// # then interleaves for the audio interface (ai.cpp). Replies are delivered immediately,      #
// # because the game spins waiting for them without re-enabling interrupts.                    #
// #                                                                                            #
// # No JAudio channel plays here any more: every sound of the game is the NW4C engine's        #
// # (host/nw4c), the sequences, the sound effects, the ME melodies (snd/JASChannel.cpp) and    #
// # the streams, played by the 3DS DSP. Until NW4C phase 8 this file also mixed the 64         #
// # channels of JASDsp::CH_BUF (AFC ADPCM and PCM16 waves read from the dummy ARAM, the        #
// # oscillators, loops, volume ramps); they are never started now, and that mixer is gone.     #
// #                                                                                            #
// # What stays, for the NW4C sounds:                                                           #
// #   the clock      each subframe (2.5 ms) is answered as the DSP program did, and the game    #
// #                  passes its tracks' and ME notes' mix on then (JASTrack.cpp: seqMain)       #
// #   the engine     the NW4C engine's subframe (nw4cTick) runs in the mixing of each subframe  #
// #                  (mixJob), on the mixer's core, under the engine lock (host/nw4c_io.c)      #
// #   the echo       the four reverb lines of JASDsp::FX_BUF (below), fed with the NW4C voices' #
// #                  echo sends (nw4c_echo.c), the only part of their sound the 3DS DSP cannot  #
// #                  make (ndsp has no auxiliary buses)                                         #
// #   the output     the echo leaves through these buffers and the audio interface (ai.cpp,     #
// #                  host/audio.c, ndsp channel 0) at the game's mixer level                    #
// # The engine and the echo run on the third core, or on the second with the 96 MB of an Old   #
// # 3DS; on the game's core when that core does not answer (takeOverMixing).                    #
// ##############################################################################################

#include <revolution/dsp.h>

#include "JSystem/JAudio2/JASDSPInterface.hpp"
#include "host.h"
#include "nw4c/nw4c.h"
#include "rvl_internal.h"
#include "SysTimer3DS.hpp"

#include <stddef.h>
#include <string.h>

// First byte of the frame sync command sent by DsyncFrame2ch and DsyncFrame4ch.
static const u32 kFrameSyncCommands[] = {0x82};

static const int kSubframeSamples = 80;
static const int kMaxSamples = 10 * kSubframeSamples;

// The mixing buffers, by the ids the game writes (JASDsp::SEND_TABLE, the reverb lines'
// destinations), mapped as Dolphin's renderer for this DSP program maps them (Zelda.cpp,
// BufferForID): 0D00 and 0D60 are the front left and right, played; 0DC0, 0E20, 0E80 and 0EE0 are
// the inputs of the four reverb lines (below); 0F40 and 0CA0, the back left and right, are not
// played (Dolphin neither: the stereo output is the front buffers).
enum MixBuffer { BUF_FRONT_LEFT, BUF_FRONT_RIGHT, BUF_REVERB0, BUF_REVERB1, BUF_REVERB_LEFT, BUF_REVERB_RIGHT, BUF_COUNT };
static const int kBufferBack = -2;  // a back buffer, or no id: not played
static const int kBufferNone = -1;  // an id this DSP program has no buffer for

static int bufferForId(u16 id) {
    switch (id) {
    case 0x0D00:
        return BUF_FRONT_LEFT;
    case 0x0D60:
        return BUF_FRONT_RIGHT;
    case 0x0DC0:
        return BUF_REVERB0;
    case 0x0E20:
        return BUF_REVERB1;
    case 0x0E80:
        return BUF_REVERB_LEFT;
    case 0x0EE0:
        return BUF_REVERB_RIGHT;
    case 0x0000:
    case 0x0F40:
    case 0x0CA0:
        return kBufferBack;
    default:
        return kBufferNone;
    }
}

static s16 clamp16(s32 v) {
    return v < -32768 ? -32768 : v > 32767 ? 32767 : static_cast< s16 >(v);
}

// ##############################################################################################
// # The reverb lines                                                                           #
// #                                                                                            #
// # Four lines, set by the game in JASDsp::FX_BUF (setFXLine; SMG's values in AudEffector.cpp: #
// # a ring of 64 subframes, 160 ms at 32 kHz, an 8-tap filter, 0x7000 into the front left for  #
// # lines 0 and 2, into the front right for 1 and 3). As Dolphin's renderer does it (Zelda.cpp, #
// # PrepareFrame, ApplyReverb, FinalizeFrame), each subframe:                                  #
// #   before the sends   the line's subframe of 160 ms ago, filtered, is added to its front     #
// #                      buffer and becomes the start of the line's input buffer               #
// #   the sends          the NW4C voices' echo sends are added on top (echoSends)              #
// #   after the sends    the input buffer goes into the ring, for 160 ms later                  #
// # So a sound with an echo send repeats every 160 ms, softer each time: the echo the game's   #
// # sounds have on the Wii, missing on the 3DS until CIA 0.23.7.                               #
// ##############################################################################################
static const int kReverbLines = 4;
static const int kReverbBuffer[kReverbLines] = {BUF_REVERB0, BUF_REVERB1, BUF_REVERB_LEFT, BUF_REVERB_RIGHT};
static s16 sReverbLast8[kReverbLines][8];  // the last 8 samples read of each line, for the filter
static u16 sReverbFrame[kReverbLines];     // the ring's subframe being read and written

static bool reverbLineOn(const JASDsp::FxBuf& line) {
    return line._0 != 0 && line._4 != nullptr && line._2 != 0;
}

// samples: the 8 older ones, then the subframe; the filtered subframe goes from samples[0] on.
static void filterReverb(s16* samples, const JASDsp::FxBuf& line) {
    for (int i = 0; i < kSubframeSamples; i++) {
        s32 sum = 0;
        for (int j = 0; j < 8; j++) {
            sum += static_cast< s32 >(samples[i + j]) * static_cast< s16 >(line._10[j]);
        }
        samples[i] = clamp16(sum >> 15);
    }
}

static void reverbBeforeSends(s32 (*buffers)[kSubframeSamples], const JASDsp::FxBuf* lines) {
    if (lines == nullptr) {
        return;
    }
    for (int r = 0; r < kReverbLines; r++) {
        const JASDsp::FxBuf& line = lines[r];
        if (!reverbLineOn(line)) {
            continue;
        }
        if (sReverbFrame[r] >= line._2) {
            sReverbFrame[r] = 0;
        }
        s16 samples[8 + kSubframeSamples];
        const s16* ring = line._4 + sReverbFrame[r] * kSubframeSamples;
        for (int i = 0; i < 8; i++) {
            samples[i] = sReverbLast8[r][i];
        }
        for (int i = 0; i < kSubframeSamples; i++) {
            samples[8 + i] = ring[i];
        }
        for (int i = 0; i < 8; i++) {
            sReverbLast8[r][i] = samples[kSubframeSamples + i];
        }
        // Bit 0: filtered before going to the front buffers; else bit 1: after.
        if (line._0 & 1) {
            filterReverb(samples, line);
        }
        const u16 ids[2] = {line._8, line._C};
        const s16 volumes[2] = {line._A, line._E};
        for (int d = 0; d < 2; d++) {
            const int buffer = bufferForId(ids[d]);
            if (buffer < 0 || volumes[d] == 0) {
                continue;
            }
            for (int i = 0; i < kSubframeSamples; i++) {
                buffers[buffer][i] += clamp16((static_cast< s32 >(samples[i]) * static_cast< u16 >(volumes[d])) >> 15);
            }
        }
        if ((line._0 & 1) == 0 && (line._0 & 2) != 0) {
            filterReverb(samples, line);
        }
        for (int i = 0; i < kSubframeSamples; i++) {
            buffers[kReverbBuffer[r]][i] = samples[i];
        }
    }
}

static void reverbAfterSends(s32 (*buffers)[kSubframeSamples], const JASDsp::FxBuf* lines) {
    if (lines == nullptr) {
        return;
    }
    for (int r = 0; r < kReverbLines; r++) {
        const JASDsp::FxBuf& line = lines[r];
        if (!reverbLineOn(line)) {
            continue;
        }
        s16* ring = line._4 + sReverbFrame[r] * kSubframeSamples;
        for (int i = 0; i < kSubframeSamples; i++) {
            ring[i] = clamp16(buffers[kReverbBuffer[r]][i]);
        }
        sReverbFrame[r] = static_cast< u16 >((sReverbFrame[r] + 1) % line._2);
    }
}

// The NW4C voices' echo sends (host/nw4c/nw4c_echo.c), into the inputs of reverb lines 2 and 3,
// where JAudio's auto mixer sent its own. The engine gives them in the units of these buffers
// (nw4c_seq.c, voiceOutput), so they go in as they are. Between reverbBeforeSends and
// reverbAfterSends.
static void echoSends(s32 (*buffers)[kSubframeSamples], const JASDsp::FxBuf* lines) {
    if (lines != nullptr) {
        nw4cEchoMix(buffers[BUF_REVERB_LEFT], buffers[BUF_REVERB_RIGHT], kSubframeSamples, 32000, 1.0f);
    }
}

// The level this mix gets on the way out (mixJob), for the sound played beside it (the NW4C
// voices and streams): 0x3999 / 4096 = 3.6, the game's DSP level 0.9 x 4 (AudParams.cpp,
// JASDsp::setDSPMixerLevel), lowered by the game when the audio resets (JASAudioReseter).
static volatile u32 sOutputLevel = 0x3999;

float rvlDspOutputLevel(void) {
    return static_cast< f32 >(sOutputLevel) / 4096.0f;
}

// ##############################################################################################
// # Frames and subframes                                                                       #
// #                                                                                            #
// # Like the DSP program, subframes are done one at a time: the first when the frame sync      #
// # arrives, each next one once the game has updated the channels for it (the release halt of  #
// # the last channel group, sent at the end of JASDSPChannel::updateAll), each followed by its  #
// # "subframe done" mail. The game's sequences run on those mails (JASTrack.cpp, seqMain).      #
// #                                                                                            #
// # A subframe is one job: where its 80 samples go, the mixer level and a copy of the reverb   #
// # lines' settings. The game needs its "subframe done" answer at once (when the answer waited  #
// # for the mixing, the next request overwrote the one still being mixed and there was no      #
// # sound), so jobs are queued for the other core, which mixes them in order. The game waits   #
// # only before it reads a mixed buffer (rvlDSPWaitMixed). When the other core is more than     #
// # 100 ms late, the game's core takes the mixing back for good.                               #
// ##############################################################################################
static u32 sFrameLeft, sFrameRight, sFrameLevel, sFrameSubframes, sFrameNext;

struct MixJob {
    u32 left, right;  // where the mixed subframe goes
    u32 frame;        // the left buffer of its frame, for rvlDSPWaitMixed
    u32 level;
    bool reverb;
    JASDsp::FxBuf lines[kReverbLines];
};
static const u32 kJobs = 32;
static MixJob sJobs[kJobs];
static volatile u32 sJobsQueued, sJobsMixed;  // total since boot
static void* sMixSemaphore;
static bool sMixStartTried, sMixReady;
static const char* sMixCoreName = "the game's core";

// Who may mix right now. Once the game's core takes it, it keeps it.
enum { MIX_FREE, MIX_WORKER, MIX_GAME };
static volatile u32 sMixOwner = MIX_FREE;

// CPU time of the mixing, and the game's waits for it, since the last log line.
static unsigned long long sMixTicks, sWaitTicks, sLongestWait;
static u32 sMixWaits;

static bool claimMixing(u32 owner) {
    return __sync_bool_compare_and_swap(&sMixOwner, MIX_FREE, owner);
}

static void mixJob(const MixJob& job) {
    const unsigned long long start = hostGetTick();
    const JASDsp::FxBuf* lines = job.reverb ? job.lines : nullptr;
    // The NW4C engine's sub-frame (host/nw4c): its sequences step, its voices take their mix
    // and their echo sends, which are mixed just below. The game's core only passes the mix of
    // its tracks and notes on (snd/JASTrack.cpp, seqMain).
    hostVoiceSubframe();  // the DSP voices take this step's calls at its time (host/voice.c)
    nw4cTick();
    // With the 96 MB of an Old 3DS there is no echo, for speed (owner, 21 Dec 2026), so nothing
    // is mixed here: the game's buffers stay the zeros JASDriver::initAI wrote. The movies'
    // sound is added later (JASDriver::updateDac).
    if (OLD3DS_LIGHT_MODE()) {
        sMixTicks += hostGetTick() - start;
        return;
    }
    static s32 sBuffers[BUF_COUNT][kSubframeSamples];
    memset(sBuffers, 0, sizeof(sBuffers));
    reverbBeforeSends(sBuffers, lines);
    echoSends(sBuffers, lines);
    // Mixer level (DSP_MIXERLEVEL = 4096 * the DSP level, dspproc.cpp): 0x1000 is unity gain.
    // Dolphin applies it the same way (Zelda.cpp, FinalizeFrame, ApplyVolumeInPlace_4_12).
    const s32* left = sBuffers[BUF_FRONT_LEFT];
    const s32* right = sBuffers[BUF_FRONT_RIGHT];
    s16* outL = reinterpret_cast< s16* >(job.left);
    s16* outR = reinterpret_cast< s16* >(job.right);
    for (int i = 0; i < kSubframeSamples; i++) {
        outL[i] = clamp16(static_cast< s32 >((static_cast< s64 >(left[i]) * job.level) >> 12));
        outR[i] = clamp16(static_cast< s32 >((static_cast< s64 >(right[i]) * job.level) >> 12));
    }
    reverbAfterSends(sBuffers, lines);
    sMixTicks += hostGetTick() - start;
}

static void mixNextJob() {
    __sync_synchronize();
    mixJob(sJobs[sJobsMixed % kJobs]);
    __sync_synchronize();
    sJobsMixed = sJobsMixed + 1;
}

// No log from here: only the game's core writes it.
static void mixWorker(void*) {
    while (true) {
        hostSemaphoreWait(sMixSemaphore);
        while (sJobsMixed != sJobsQueued) {
            if (!claimMixing(MIX_WORKER)) {
                return;
            }
            mixNextJob();
            __sync_synchronize();
            sMixOwner = MIX_FREE;
        }
    }
}

static bool mixOnOtherCore() {
    if (!sMixStartTried) {
        sMixStartTried = true;
        if (hostDebugMixCore()) {
            sMixSemaphore = hostSemaphoreCreate();
            if (hostLowMemory()) {
                sMixReady = hostCore1ThreadCreate(mixWorker, nullptr, 0x8000) != 0;
            } else {
                sMixReady = hostCore2ThreadCreate(mixWorker, nullptr, 0x8000) != 0;
            }
            if (sMixReady) {
                sMixCoreName = hostLowMemory() ? "core 1" : "core 2";
            }
        }
        hostLog("dsp: mixing on %s\n", sMixCoreName);
    }
    return sMixReady;
}

static void takeOverMixing() {
    if (!sMixReady) {
        return;
    }
    // The other core finishes its job first: both would use the same reverb lines.
    while (!claimMixing(MIX_GAME)) {
        hostSleepMicroseconds(200);
    }
    __sync_synchronize();
    sMixReady = false;
    hostLog("dsp: %s not answering (%lu of %lu subframes mixed), mixing on the game's core\n", sMixCoreName,
            static_cast< unsigned long >(sJobsMixed), static_cast< unsigned long >(sJobsQueued));
    while (sJobsMixed != sJobsQueued) {
        mixNextJob();
    }
}

// Waits until that many jobs are mixed; false when the game's core had to take over.
static bool waitForJobs(u32 jobs) {
    if (static_cast< s32 >(jobs - sJobsMixed) <= 0) {
        __sync_synchronize();
        return true;
    }
    sMixWaits++;
    const unsigned long long start = hostGetTick();
    while (static_cast< s32 >(jobs - sJobsMixed) > 0) {
        if (hostGetTick() - start > hostGetTickFrequency() / 10) {
            takeOverMixing();
            return false;
        }
        hostSleepMicroseconds(200);
    }
    __sync_synchronize();
    const unsigned long long waited = hostGetTick() - start;
    sWaitTicks += waited;
    if (waited > sLongestWait) {
        sLongestWait = waited;
    }
    return true;
}

// About every 5 seconds: mixing time and waits.
static void logMixing(u32 index) {
    static u32 sFrames;
    if (index != 0 || ++sFrames % 300 != 1) {
        return;
    }
    const unsigned long long ms = hostGetTickFrequency() / 1000;
    hostLog("dsp: %lu ms of sound engine and echo on %s, %lu waits for it, %lu ms (longest %lu)\n",
            static_cast< unsigned long >(sMixTicks / ms), sMixCoreName,
            static_cast< unsigned long >(sMixWaits), static_cast< unsigned long >(sWaitTicks / ms),
            static_cast< unsigned long >(sLongestWait / ms));
    hostLog("dsp: %lu frames, %lu subframes, level %04lX\n", static_cast< unsigned long >(sFrames),
            static_cast< unsigned long >(sFrameSubframes), static_cast< unsigned long >(sFrameLevel));
    sMixTicks = sWaitTicks = sLongestWait = 0;
    sMixWaits = 0;
}

// Queued for the other core, or mixed here when there is none.
static void requestSubframe(u32 index) {
    MixJob job;
    job.left = sFrameLeft + index * kSubframeSamples * sizeof(s16);
    job.right = sFrameRight + index * kSubframeSamples * sizeof(s16);
    job.frame = sFrameLeft;
    job.level = sFrameLevel;
    job.reverb = JASDsp::FX_BUF != nullptr && !OLD3DS_LIGHT_MODE();  // light mode: no echo
    if (job.reverb) {
        memcpy(job.lines, JASDsp::FX_BUF, sizeof(job.lines));
    }
    logMixing(index);

    if (mixOnOtherCore()) {
        while (sJobsQueued - sJobsMixed >= kJobs && waitForJobs(sJobsMixed + 1)) {
        }
    }
    if (sMixReady) {
        sJobs[sJobsQueued % kJobs] = job;
        __sync_synchronize();
        sJobsQueued = sJobsQueued + 1;
        hostSemaphoreSignal(sMixSemaphore);
    } else {
        mixJob(job);
    }
}

extern "C" void rvlDSPWaitMixed(const void* pLeft) {
    if (!sMixReady || OLD3DS_LIGHT_MODE()) {  // light mode: always silent (mixJob)
        return;
    }
    const u32 frame = reinterpret_cast< u32 >(pLeft);
    u32 last = sJobsMixed;
    for (u32 j = last; j != sJobsQueued; j++) {
        if (sJobs[j % kJobs].frame == frame) {
            last = j + 1;
        }
    }
    waitForJobs(last);
}

// Called by ARStartDMA (aralt.c) before ARAM is overwritten: the mixer read waves from there.
// It reads nothing from ARAM now, so there is nothing to wait for.
extern "C" void rvlDSPWaitQueue(void) {
}

// ##############################################################################################
// # The mailboxes                                                                              #
// #                                                                                            #
// # The command being received and the reply waiting to be read by the game.                   #
// ##############################################################################################
// Mails of the command being received.
static u32 sMails[8];
static u32 sMailCount;

static DSPTaskInfo* sTask;
static u32 sReply;
static bool sReplyPending;
static u32 sMailsLeft;
static bool sExpectCount = true;
static u32 sCommand;
static bool sHaveCommand;

static void reply(u32 mail) {
    sReply = mail;
    sReplyPending = true;

    if (sTask != nullptr && sTask->req_cb != nullptr) {
        sTask->req_cb(sTask);
    }
}

extern "C" {

// ##############################################################################################
// # The DSP functions                                                                          #
// #                                                                                            #
// # Booting the task, the two mailboxes, and the commands: each complete command is answered,  #
// # and a frame sync starts its first subframe.                                                #
// ##############################################################################################
void DSPInit(void) {
}

void __DSP_boot_task(DSPTaskInfo* pTask) {
    sTask = pTask;
    if (pTask->init_cb != nullptr) {
        pTask->init_cb(pTask);
    }
}

// Bit 31 set means "a mail is waiting". The boot handshake waits for a first mail.
u32 DSPCheckMailFromDSP(void) {
    return sReplyPending || sTask != nullptr ? 0x80000000 | sReply : 0;
}

u32 DSPReadMailFromDSP(void) {
    sReplyPending = false;
    return sReply;
}

// Zero means the DSP has read the previous mail.
u32 DSPCheckMailToDSP(void) {
    return 0;
}

void DSPSendMailToDSP(u32 mail) {
    // Profile timing (SysTimer3DS.hpp, type 75).
    SysTimer3DS timer3DS(75);
    if (sExpectCount) {
        sMailsLeft = mail == 0 ? 1 : mail;
        sExpectCount = false;
        sHaveCommand = false;
        sMailCount = 0;
        return;
    }

    if (!sHaveCommand) {
        sCommand = mail;
        sHaveCommand = true;
    }
    if (sMailCount < sizeof(sMails) / sizeof(sMails[0])) {
        sMails[sMailCount++] = mail;
    }

    if (--sMailsLeft == 0) {
        sExpectCount = true;

        u32 opcode = sCommand >> 24;
        bool frameSync = false;
        for (u32 i = 0; i < sizeof(kFrameSyncCommands) / sizeof(kFrameSyncCommands[0]); i++) {
            frameSync |= opcode == kFrameSyncCommands[i];
        }
        bool mixed = false;
        if (opcode == 0x82 && sMailCount >= 3) {
            sFrameLevel = sMails[0] & 0xFFFF;
            sOutputLevel = sFrameLevel;
            sFrameSubframes = (sMails[0] >> 16) & 0xFF;
            if (sFrameSubframes * kSubframeSamples > kMaxSamples) {
                sFrameSubframes = kMaxSamples / kSubframeSamples;
            }
            sFrameLeft = sMails[1];
            sFrameRight = sMails[2];
            sFrameNext = 0;
            if (sFrameSubframes != 0) {
                requestSubframe(sFrameNext++);
                mixed = true;
            }
        }

        if (opcode < 0x80) {
            // Release halt (DSPReleaseHalt2: group, active channel map): sent after each group of
            // 16 channels is updated; no reply is expected. After the last group (3) the next
            // subframe is done.
            if ((sCommand >> 16) == 3 && sFrameNext < sFrameSubframes) {
                requestSubframe(sFrameNext++);
                reply(0xF355FF00);
            }
        } else if (frameSync) {
            // One "subframe done" per subframe: JASAudioThread counts them down (updateDSP after
            // each, finishDSPFrame, which starts the next frame, after the last); this is the
            // first one, the others follow the updates.
            if (mixed || sFrameSubframes == 0) {
                reply(0xF355FF00);
            }
        } else {
            reply(0xF3550000 | (sCommand >> 16));
        }
    }
}

void DSPAssertInt(void) {
}

}  // extern "C"
