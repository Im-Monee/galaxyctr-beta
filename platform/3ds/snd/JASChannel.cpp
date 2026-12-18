// ##############################################################################################
// # JASChannel on the NW4C engine (replaces src/JSystem/JAudio2/JASChannel.cpp, configure.py)  #
// #                                                                                            #
// # A JAudio channel is one playing note. With NW4C audio only the ME melodies (AudMeTrack,    #
// # the notes in tune with the music) still play notes through JAudio's interface: the         #
// # sequences are NW4C players (snd/JASTrack.cpp) and their Wii BMS starts no channel. So a    #
// # channel here is a direct note of the NW4C engine (host/nw4c/nw4c.h, nw4cNoteOn) on the ME  #
// # instruments' bank (GALAXY_ME_INSTRUMENTS, written by tools/3ds/nw4c_audio.py), and no      #
// # JAudio DSP channel or mixer is involved.                                                   #
// #                                                                                            #
// # JASBank::noteOn (Game/AudioLib/OverwriteJAudio.cpp) fills a channel with the key and the   #
// # velocity, then play() lists it; the ME bank's program comes from the JAudio bank and       #
// # program of the channel's AudMeTrack (meProgram). Like JAudio's first DSP update            #
// # (initialUpdateDSPChannel), the next sub-frame (nw4cChannelsUpdate, called by               #
// # snd/JASTrack.cpp before nw4cTick) calls CB_START and starts the note: by then AudMeTrack    #
// # has set the channel's mix, its envelope (cmdSimpleAdsr: a linear attack) and its direct    #
// # release. Every later sub-frame calls CB_PLAY, counts the update timer down to CB_TIMER and  #
// # passes the mix on (mParams: volume, pitch, bend, pan, echo; pause). release() releases the  #
// # note with JAudio's direct release (bits 0-13 in 1/600 s, 14-15 the curve) or the bank's.   #
// # A channel is deleted when its note has ended, calling CB_STOP if it still has a callback,  #
// # as JAudio deletes it when its DSP channel stops. A released channel paused stops at once,  #
// # as in JASChannel::updateDSPChannel.                                                        #
// #                                                                                            #
// # Priority: JAudio's low byte (the play priority) becomes an NW4C player priority, so an ME  #
// # note competes for the engine's voices like a sound of that player priority.               #
// # The ME bank's sound is prepared and held in memory from the first sub-frame, with every    #
// # wave of the ME instruments (nw4c_audio.py names them all in its sequence), so a note never #
// # waits for the SD card.                                                                     #
// ##############################################################################################
#include "JSystem/JAudio2/JASChannel.hpp"
#include "JSystem/JAudio2/JASCalc.hpp"
#include "Game/RhythmLib/AudMeChannelMgr.hpp"
#include "Game/RhythmLib/AudMeTrack.hpp"
#include "JSystem/JSupport/JSupport.hpp"
#include "nw4c_game.hpp"
#include "host.h"
#include "nw4c/nw4c.h"
#include <revolution/os.h>

OSMessageQueue JASChannel::sBankDisposeMsgQ;
OSMessage JASChannel::sBankDisposeMsg[16];
OSMessage JASChannel::sBankDisposeList[16];
int JASChannel::sBankDisposeListSize;

namespace {
    // A playing channel: its note's handle once started (nw4cNoteOn), -1 before.
    struct Live {
        JASChannel* channel;
        int note;
    };

    Live sLive[NW4C_DIRECT_NOTES];

    const char kMeBankSound[] = "GALAXY_ME_INSTRUMENTS";
    int sMeSound = -2;  // -2 not looked up yet, -1 missing (an NW4C folder converted before it)
    bool sMeHeld;

    Live* liveOf(const JASChannel* channel) {
        for (int i = 0; i < NW4C_DIRECT_NOTES; i++) {
            if (sLive[i].channel == channel) {
                return &sLive[i];
            }
        }
        return nullptr;
    }

    // The ME bank's sound: looked up once, then prepared every sub-frame until it is in memory
    // (hostNw4cPrepare), then held there for good.
    int meSound() {
        if (sMeSound == -2) {
            const Nw4cArchive* archive = hostNw4cArchive();
            if (archive == nullptr) {
                return -1;
            }
            sMeSound = nw4cFindSound(archive, kMeBankSound);
            if (sMeSound < 0) {
                hostLog("nw4c: %s missing from Galaxy.bcsar, the ME melodies are silent (convert the NW4C audio again)\n", kMeBankSound);
            }
        }
        if (sMeSound >= 0 && !sMeHeld && hostNw4cPrepare(sMeSound) == 2) {
            nw4cHostHold(sMeSound, 1);
            sMeHeld = true;
        }
        return sMeHeld ? sMeSound : -1;
    }

    // The ME instruments, in the order of the ME bank's programs (ME_INSTRUMENTS in
    // tools/3ds/nw4c_audio.py, which must match): JAudio bank and program.
    const u16 kMeInstruments[][2] = {
        {0, 0x06},  {0, 0x08},  {0, 0x09}, {0, 0x0A}, {0, 0x0C}, {0, 0x10}, {9, 0x01},
        {9, 0x02},  {9, 0x03},  {9, 0x04}, {64, 0x0A}, {64, 0x3E}, {72, 0x0B}, {72, 0x36},
    };

    // The ME bank's program of a channel: the JAudio bank and program its AudMeTrack plays
    // (the channel's callback data is the track's AudMeChannelMgr). -1 for any other channel,
    // or an instrument the ME sequences of JaiMe.arc never used.
    int meProgram(const JASChannel* channel) {
        if (channel->mCallback != AudMeTrack::channelUpdateCallback || channel->mCallbackData == nullptr) {
            return -1;
        }
        const AudMeTrack* track = static_cast< const AudMeChannelMgr* >(channel->mCallbackData)->mTrack;
        if (track == nullptr) {
            return -1;
        }
        for (int i = 0; i < static_cast< int >(sizeof(kMeInstruments) / sizeof(kMeInstruments[0])); i++) {
            if (kMeInstruments[i][0] == track->getBankNumber() && kMeInstruments[i][1] == track->getProgNumber()) {
                return i;
            }
        }
        static int sReports;
        if (sReports < 8) {
            sReports++;
            hostLog("nw4c: ME instrument bank %u program 0x%02x not in the ME bank\n", track->getBankNumber(), track->getProgNumber());
        }
        return -1;
    }

    // The ME's own envelope (AudMeTrack::setOscAdsr through overwriteOsc): a volume table whose
    // first point rises linearly to full level in so many oscillator ticks (600 a second at rate
    // 1). 0: the channel keeps the bank's envelope.
    float attackSeconds(const JASChannel* channel) {
        const JASOscillator& osc = channel->mOscillators[0];
        if (!osc.isValid() || osc.mData->mTarget != JASOscillator::TARGET_VOLUME || osc.mData->mTable == nullptr) {
            return 0.0f;
        }
        const JASOscillator::Point& attack = osc.mData->mTable[0];
        float rate = osc.mData->_04 > 0.0f ? osc.mData->_04 : 1.0f;
        return attack._0 == 0 && attack._2 > 0 ? static_cast< f32 >(attack._2) / (600.0f * rate) : 0.0f;
    }
}  // namespace

JASChannel::JASChannel(Callback i_callback, void* i_callbackData)
    : mStatus(STATUS_STOP), mDspCh(nullptr), mCallback(i_callback), mCallbackData(i_callbackData), mUpdateTimer(0), mBankDisposeID(nullptr), mKey(0),
      mVelocity(0x7f), mKeySweep(0.0f), mKeySweepTarget(0.0f), mKeySweepCount(0), mSkipSamples(0) {
    mChannelType = JASChannel::CH_WAVE;
    mWavePtr = 0;
    for (int i = 0; i < BUSOUT_CPUCH; i++) {
        mMixConfig[i].whole = 0;
    }
    mPriority = 0x13f;
    mPauseFlag = false;
}

JASChannel::~JASChannel() {
    Live* live = liveOf(this);
    if (live != nullptr) {
        if (live->note >= 0) {
            nw4cNoteStop(live->note);
        }
        live->channel = nullptr;
    }
    if (mCallback != nullptr) {
        mCallback(CB_STOP, this, nullptr, mCallbackData);
    }
}

int JASChannel::play() {
    BOOL enabled = OSDisableInterrupts();
    Live* live = liveOf(nullptr);
    if (live != nullptr) {
        live->channel = this;
        live->note = -1;
    }
    OSRestoreInterrupts(enabled);
    if (live == nullptr) {
        delete this;
        return 0;
    }
    mStatus = STATUS_PLAY;
    return 1;
}

int JASChannel::playForce() {
    return play();
}

void JASChannel::release(u16 i_directRelease) {
    if (mStatus != STATUS_PLAY) {
        return;
    }
    if (i_directRelease != 0) {
        setDirectRelease(i_directRelease);
    }
    mStatus = STATUS_RELEASE;
    Live* live = liveOf(this);
    if (live != nullptr && live->note >= 0) {
        nw4cNoteOff(live->note, mOscillators[0].mDirectRelease);
    }
}

void JASChannel::setOscInit(u32 oscnum, JASOscillator::Data const* i_data) {
    mOscillators[oscnum].initStart(i_data);
}

void JASChannel::setMixConfig(u32 bus, u16 i_config) {
    mMixConfig[bus].whole = i_config;
}

void JASChannel::free() {
    mCallback = nullptr;
    mCallbackData = nullptr;
}

void JASChannel::initBankDisposeMsgQueue() {
    OSInitMessageQueue(&sBankDisposeMsgQ, sBankDisposeMsg, 0x10);
    sBankDisposeListSize = 0;
}

void JASChannel::receiveBankDisposeMsg() {
    OSMessage msg;
    for (sBankDisposeListSize = 0; OSReceiveMessage(&sBankDisposeMsgQ, &msg, OS_MESSAGE_NOBLOCK); sBankDisposeListSize++) {
        sBankDisposeList[sBankDisposeListSize] = msg;
    }
}

bool JASChannel::checkBankDispose() const {
    if (mBankDisposeID == nullptr) {
        return false;
    }
    for (int i = 0; i < sBankDisposeListSize; i++) {
        if (mBankDisposeID == sBankDisposeList[i]) {
            return true;
        }
    }
    return false;
}

// ##############################################################################################
// # One sub-frame of every channel (see the top of the file)                                   #
// ##############################################################################################
void nw4cChannelsUpdate() {
    int sound = meSound();
    for (int i = 0; i < NW4C_DIRECT_NOTES; i++) {
        JASChannel* channel = sLive[i].channel;
        if (channel == nullptr) {
            continue;
        }
        if (sLive[i].note < 0) {
            if (channel->mCallback != nullptr) {
                channel->mCallback(JASChannel::CB_START, channel, nullptr, channel->mCallbackData);
            }
            // JASBank::noteOn (snd/OverwriteJAudio.cpp) keeps the key relative to the default
            // base key, 60 (setKey); the NW4C bank maps the played key itself.
            int program = meProgram(channel);
            int key = channel->mKey + channel->mWaveInfo.mBaseKey;
            int priority = JSULoByte(channel->mPriority) * 128 + 127;
            sLive[i].note = sound < 0 || program < 0 ? -1 : nw4cNoteOn(sound, program, key, channel->mVelocity, priority, attackSeconds(channel));
            if (sLive[i].note < 0) {
                delete channel;
                continue;
            }
            if (channel->mStatus == JASChannel::STATUS_RELEASE) {
                nw4cNoteOff(sLive[i].note, channel->mOscillators[0].mDirectRelease);
            }
        } else if (channel->mCallback != nullptr) {
            channel->mCallback(JASChannel::CB_PLAY, channel, nullptr, channel->mCallbackData);
        }
        if (!nw4cNoteActive(sLive[i].note) || (channel->mPauseFlag && channel->mStatus == JASChannel::STATUS_RELEASE)) {
            delete channel;
            continue;
        }
        if (!channel->mPauseFlag && channel->mUpdateTimer != 0) {
            if (--channel->mUpdateTimer == 0 && channel->mCallback != nullptr) {
                channel->mCallback(JASChannel::CB_TIMER, channel, nullptr, channel->mCallbackData);
            }
        }
        const JASChannelParams& params = channel->mParams;
        f32 pitch = params.mPitch * JASCalc::pow2(params._8 / 12.0f);
        nw4cNoteSetMix(sLive[i].note, params.mVolume, pitch, params.mPan, params.mFxMix, NW4C_FILTER_OFF, channel->mPauseFlag);
    }
}
