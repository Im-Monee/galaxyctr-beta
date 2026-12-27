// JASTrack for the 3DS: a JAudio track that plays an NW4C sequence (host/nw4c/nw4c.h).
//
// Replaces src/JSystem/JAudio2/JASTrack.cpp in the 3DS build (tools/3ds/configure.py). Most of
// the file is the decomp's, unchanged, because the game and JAudio call its methods directly
// (volume moves, mute, pause, ports, filters, child tracks). What changes is the sequence:
//   setSeqData  JAudio's data managers (snd/JAUSeqCollection.cpp, snd/JAUSeqDataBlockMgr.cpp)
//               hand over a marker and the archive's sound instead of BMS data
//   seqMain     every sub-frame (2.5 ms) the root track starts its NW4C player, sends it the mix
//               JAudio computed (volume, pitch, pan, tempo, pause, mute, filter), links the
//               player's tracks to child tracks, and closes when the player has ended
//   writePort   a port the game writes becomes the sequence's local variable (Ogu's mapping)
//   TList::seqMain  runs the engine's sub-frame after the tracks
// Child tracks: a JAISeq builds a tree before it starts (outputTrack, a group, 16 tracks), and
// NW4C track n is getChildTrack(n), the group's child n. A JAISe has none, so the root creates
// child n when NW4C track n opens, as the BMS's open-track did: AudSeStrategy filters them.
//
// A music sequence also gets its BMS (snd/JAUSeqDataBlockMgr.cpp), which runs as on the Wii
// on the same tracks but silently: no note starts a JAudio channel. It is there for its data,
// which the NW4C sequences do not have: AudRhythmSeqParser (set on the tracks by
// AudRhythmMeSystem::setSeq) reads the beats, chords and scales from its notes, adjusts its
// tempo to the stream's, and the game reads the ports it writes. The NW4C player follows the
// adjusted tempo. Its moves and filters only concern its own (silent) notes, so the NW4C
// player's mix comes from JAudio's sound parameters alone.
//
// The ME melodies (AudMeTrack) are not JASTracks: they still play on JAudio's own engine.

#include "JSystem/JAudio2/JASTrack.hpp"
#include "Game/RhythmLib/AudRhythmSeqParser.hpp"
#include "JSystem/JAudio2/JASAiCtrl.hpp"
#include "JSystem/JAudio2/JASAudioThread.hpp"
#include "JSystem/JAudio2/JASBankTable.hpp"
#include "JSystem/JAudio2/JASCalc.hpp"
#include "JSystem/JAudio2/JASCriticalSection.hpp"
#include "JSystem/JAudio2/JASDSPInterface.hpp"
#include "JSystem/JAudio2/JASDriverIF.hpp"
#include "JSystem/JAudio2/JASLfo.hpp"
#include "JSystem/JAudio2/JASSoundParams.hpp"
#include "host.h"
#include "nw4c/nw4c.h"
#include "nw4c_game.hpp"
#include "SysTimer3DS.hpp"

#include <cstring>
#include <revolution/os.h>

// ##############################################################################################
// # Fields used by this version                                                                #
// #                                                                                            #
// # The class keeps the decomp's layout (JAISe holds its track by value). Fields only a BMS    #
// # sequence used carry the NW4C state:                                                        #
// #   mFIR[0]      archive sound + 1 (0: none)                                                 #
// #   mFIR[1]      1 once the player was started (or could not be)                            #
// #   mFIR[2]      on a child this file created: its NW4C track + 1                            #
// #   mFIR[3]      the BMS beside it: 0 none, 1 running, 2 ended                               #
// #   mFIR[4]      Old 3DS: the NW4C tracks open when the mix was last passed on (a bit each)  #
// #   mSkipSample  player handle + 1 (0: none)                                                 #
// # The FIR filter (setFIR) only shaped JAudio channels, which these tracks no longer start.  #
// ##############################################################################################
namespace {
    int trackSound(const JASTrack* t) {
        return t->mFIR[0] - 1;
    }

    int trackPlayer(const JASTrack* t) {
        return (int)t->mSkipSample - 1;
    }

    void trackClear(JASTrack* t) {
        t->mFIR[0] = 0;
        t->mFIR[1] = 0;
        t->mFIR[2] = 0;
        t->mFIR[3] = 0;
        t->mFIR[4] = 0;
        t->mSkipSample = 0;
    }

    const s16 BMS_RUNNING = 1;
    const s16 BMS_ENDED = 2;

    // The tempo the rhythm parser gave the root (the BMS's own, adjusted to the stream: see
    // AudRhythmSeqParser::execNoteOnMidi) over the BMS's own, for the NW4C player.
    f32 rhythmTempoRate(const JASTrack* root) {
        const JASSeqParser* parser = root->mSeqCtrl.mParser;
        if (root->mFIR[3] != BMS_RUNNING || parser == &JASSeqCtrl::sDefaultParser) {
            return 1.0f;
        }
        f32 own = static_cast< const AudRhythmSeqParser* >(parser)->mTempo;  // the game's only other parser
        return own > 0.0f ? root->mTempo / own : 1.0f;
    }

    // JAudio's cutoff index of the track's filter (setIIR copies one of sIIRCutoff's entries).
    int cutoffOf(const JASTrack* t) {
        if (!(t->mFilterMode & 0x20)) {
            return NW4C_FILTER_OFF;
        }
        // Asked about 400 times a second for every track: the track's last answer first.
        static u8 sLast[64];
        u8& last = sLast[reinterpret_cast< uintptr_t >(t) / sizeof(JASTrack) % 64];
        if (memcmp(sIIRCutoff[last], t->mIIR, sizeof(sIIRCutoff[last])) == 0) {
            return last;
        }
        for (int i = 0; i < 128; i++) {
            if (memcmp(sIIRCutoff[i], t->mIIR, sizeof(sIIRCutoff[i])) == 0) {
                last = static_cast< u8 >(i);
                return i;
            }
        }
        return NW4C_FILTER_OFF;
    }

    // The track's mix: the JAudio parameters of its first channel manager (the sound, or a
    // JAISoundChild), as JASTrack::updateTrack applies them. The track's own moves are left
    // out: only a BMS sets them (for its silent notes), the NW4C sequence has its own. The fxmix
    // is the echo send: the zone's echo reaches it through the sound (AudSeStrategy::calc).
    void mixOf(const JASTrack* t, f32* volume, f32* pitch, f32* pan, f32* fxmix) {
        f32 v = 1.0f;
        f32 p = 1.0f;
        f32 pn = 0.5f;
        f32 fx = 0.0f;
        const JASSoundParams* params = t->mChannelMgrs[0] != nullptr ? t->mChannelMgrs[0]->mSoundParams : nullptr;
        if (params != nullptr) {
            v = params->mVolume;
            p = params->mPitch;
            pn = params->mPan;
            fx = params->mFxMix;
        }
        *volume = v;
        *pitch = p;
        *pan = pn;
        *fxmix = fx;
    }

    // The child track standing for NW4C track n, created for a JAISe when `create`.
    JASTrack* childFor(JASTrack* root, int n, bool create) {
        JASTrack* group = root->getChild(0);
        if (group != nullptr && group->mFIR[2] == 0) {
            return group->getChild(n);  // a JAISeq's tree
        }
        JASTrack* child = root->getChild(n);
        if (child == nullptr && create) {
            child = new JASTrack();
            if (child != nullptr) {
                child->setAutoDelete(true);
                root->connectChild(n, child);
                child->mFIR[2] = (s16)(n + 1);
                child->mStatus = JASTrack::STATUS_RUN;
            }
        }
        return child;
    }
}  // namespace

JASTrack::JASTrack() : mSeqCtrl(), mRegisterParam(), mDefaultChannelMgr(this), mChannelMgrCount(1), mStatus(STATUS_FREE), mNode() {
    mChannelMgrs[0] = &mDefaultChannelMgr;
    for (u32 i = 1; i < 4; i++) {
        mChannelMgrs[i] = nullptr;
    }

    init();
}

JASDefaultBankTable JASTrack::sDefaultBankTable;

JASTrack::TList JASTrack::sTrackList;

static const JASOscillator::Point sDefaultAdsr[4] = {{0, 0, 0x7fff}, {0, 0, 0x7fff}, {0, 0, 0}, {0xe, 0, 0}};

const JASOscillator::Data JASTrack::sEnvOsc = {0, 1.0f, 0, 0, 1.0f, 0.0f};

const JASOscillator::Data JASTrack::sPitchEnvOsc = {1, 1.0f, 0, 0, 1.0f, 0.0f};

JASTrack::~JASTrack() {
    for (int i = 1; i < 4; i++) {
        delete mChannelMgrs[i];
    }
}

void JASTrack::setChannelMgrCount(u32 count) {
    mChannelMgrCount = 1;
    for (u32 i = 1; i < count; i++, mChannelMgrCount++) {
        if (mChannelMgrs[i]) {
            continue;
        }

        if (!(mChannelMgrs[i] = new TChannelMgr(this))) {
            return;
        }
    }

    for (u32 i = mChannelMgrCount; i < 4; i++) {
        if (mChannelMgrs[i]) {
            delete mChannelMgrs[i];
            mChannelMgrs[i] = nullptr;
        }
    }
}

void JASTrack::init() {
    mSeqCtrl.init();
    mTrackPort.init();
    initTimed();
    mRegisterParam.init();

    memcpy(mOscParam, &sEnvOsc, 0x18);
    memcpy(mOscParam + 1, &sPitchEnvOsc, 0x18);
    for (int i = 0; i < 4; i++) {
        mOscPoint[i] = sDefaultAdsr[i];
    }

    mParent = nullptr;

    for (u32 i = 0; i < 0x10; i++) {
        mChildren[i] = nullptr;
    }

    mChannelMgrs[0]->init();
    mChannelMgrCount = 1;
    for (int i = 1; i < 4; i++) {
        if (mChannelMgrs[i]) {
            delete mChannelMgrs[i];
            mChannelMgrs[i] = nullptr;
        }
    }

    mBankTable = &sDefaultBankTable;

    mPlaytime = 1.0f;
    mSampleInterval = 1.0f;

    mVibDepth = 0.0f;
    mVibPitch = 1.0f;
    mTremDepth = 0.0f;
    mTremPitch = 1.0f;

    mVibDelay = 0;
    mTremDelay = 0;

    mPanPower = 1.0f;
    mDirectRelease = 0;
    mSkipSample = 0;
    mTempo = 120;
    mTimebase = 48;
    mTempoRate = 1.0f;
    updateTempo();

    mTranspose = 0;
    mPitch = 60;

    mBankNumber = 0;
    mProgNumber = 0xF0;
    mBendSense = 0xC;
    mNoteOnPrio = 0x40;
    mReleasePrio = 0;
    mGateRate = 100;

    mMixConfig[0] = 0x150;
    mMixConfig[1] = 0x210;
    mMixConfig[2] = 0x352;
    mMixConfig[3] = 0x412;
    mMixConfig[4] = 0;
    mMixConfig[5] = 0;

    for (u32 i = 0; i < 8; i++) {
        mFIR[i] = 0;
    }

    mFIR[0] = 0x7fff;
    for (u32 i = 0; i < 8; i++) {
        mIIR[i] = 0;
    }

    mIIR[0] = 0x7fff;
    mFilterMode = 0;

    mPauseFlag = false;
    mIsMute = false;
    mIsDirectlyPlayed = true;
    mInvalidateSeq = true;
    mIsOwnedByParent = false;
    mReadyToPlay = false;
    mIsStopped = false;

    trackClear(this);  // 3DS: no NW4C player yet (mFIR was set above)
    mStatus = STATUS_FREE;
}

void JASTrack::initTimed() {
    mMoveParam.array[0].mValue = 1.0f;
    mMoveParam.array[1].mValue = 0.0f;
    mMoveParam.array[3].mValue = 0.5f;
    mMoveParam.array[2].mValue = 0.0f;
    mMoveParam.array[4].mValue = 0.0f;
    mMoveParam.array[5].mValue = 0.0f;

    for (u32 i = 0; i < 6; i++) {
        mMoveParam.array[i].mCount = 0;
        mMoveParam.array[i].mTarget = mMoveParam.array[i].mValue;
    }
}

void JASTrack::inherit(const JASTrack& rParent) {
    mIsDirectlyPlayed = rParent.mIsDirectlyPlayed;

    mBankNumber = rParent.mBankNumber;
    mProgNumber = rParent.mProgNumber;

    mNoteOnPrio = rParent.mNoteOnPrio;
    mReleasePrio = rParent.mReleasePrio;

    // 3DS: mSkipSample and mFIR hold the root's NW4C state (see above), not inherited.

    for (u32 i = 0; i < 8; i++) {
        mIIR[i] = rParent.mIIR[i];
    }

    mFilterMode = rParent.mFilterMode;

    for (u32 i = 0; i < 6; i++) {
        mMixConfig[i] = rParent.mMixConfig[i];
    }
}

void JASTrack::assignExtBuffer(u32 mgr, JASSoundParams* buffer) {
    mChannelMgrs[mgr]->mSoundParams = buffer;
}

// 3DS: the marker of nw4c_game.cpp and the archive's sound, or a music's BMS with the archive's
// sound in the offset's high bits (nw4c_game.hpp).
void JASTrack::setSeqData(void* data, u32 offset) {
    trackClear(this);
    if (data == gNw4cSeqMarker) {
        mFIR[0] = (s16)(offset + 1);
    } else if (data != nullptr) {
        mSeqCtrl.start(data, offset & ((1u << NW4C_BMS_OFFSET_BITS) - 1));
        if (mParent != nullptr) {
            return;  // a child the BMS opened (JASSeqParser's open-track): the root holds the state
        }
        mFIR[0] = (s16)(offset >> NW4C_BMS_OFFSET_BITS);
        mFIR[3] = BMS_RUNNING;
        static int sReports;
        if (sReports < 16) {
            sReports++;
            hostLog("nw4c: music BMS started, NW4C sound %d\n", trackSound(this));
        }
    }
}

void JASTrack::startSeq() {
    JASCriticalSection lock;
    sTrackList.append(this);
    mStatus = STATUS_RUN;
}

void JASTrack::stopSeq() {
    JASCriticalSection lock;
    mIsStopped = true;
}

void JASTrack::start() {
    mStatus = STATUS_RUN;
}

void JASTrack::close() {
    if (trackPlayer(this) >= 0) {
        nw4cPlayerStop(trackPlayer(this));  // 3DS: its voices fade out on their own
        mSkipSample = 0;
    }
    for (s32 i = 0; i < 16; i++) {
        JASTrack* currChild = mChildren[i];
        if (currChild != nullptr) {
            currChild->close();
            if (currChild->mIsOwnedByParent) {
                delete currChild;
                mChildren[i] = nullptr;
            }
        }
    }

    for (s32 i = 0; i < mChannelMgrCount; i++) {
        if (mChannelMgrs[i] != nullptr) {
            mChannelMgrs[i]->releaseAll();
        }
    }

    mParent = nullptr;
    mStatus = STATUS_STOPPED;
}

bool JASTrack::connectChild(u32 idx, JASTrack* child) {
    if (mChildren[idx] != nullptr) {
        return false;
    }

    child->mParent = this;
    mChildren[idx] = child;
    return true;
}

void JASTrack::closeChild(u32 idx) {
    JASTrack* child = mChildren[idx];
    if (child != nullptr) {
        getRootTrack()->updateSeq(false, 1.0f);
        child->close();
        if (child->mIsOwnedByParent) {
            delete child;
            mChildren[idx] = nullptr;
        }
    }
}

JASTrack* JASTrack::openChild(u32 idx) {
    JASTrack* child = mChildren[idx];
    if (child != nullptr) {
        switch (child->mStatus) {
        case 0:
            break;
        case 1:
            getRootTrack()->updateSeq(false, 1.0f);
            child->close();
        case 2:
            bool tmp = child->mIsOwnedByParent;
            child->init();
            child->mIsOwnedByParent = tmp;
            mChildren[idx] = nullptr;
            connectChild(idx, child);
            break;
        }
    } else {
        if (!(child = new JASTrack())) {
            return nullptr;
        }

        child->mIsOwnedByParent = true;
        connectChild(idx, child);
    }

    child->setChannelMgrCount(mChannelMgrCount);
    child->inherit(*this);
    return child;
}

void JASTrack::connectBus(int idx, int bus) {
    mMixConfig[idx] = bus;
}

void JASTrack::setLatestKey(u8 key) {
    mPitch = key;
    mPitch += getTransposeTotal();
}

// 3DS: a BMS's notes are silent (the NW4C sequence plays the sound), so they start no channel.
// The rhythm parser's note handling around them is unchanged.
bool JASTrack::noteOn(u32 channelNum, u32 pitch, u32 velocity) {
    return !isMute();
}

bool JASTrack::gateOn(u32 transposedPitch, u32 velocity, f32 seqTime, u32 flags) {
    mPitch = transposedPitch + getTransposeTotal();
    mReadyToPlay = flags & 2;
    return true;
}

bool JASTrack::noteOff(u32 a, u16 b) {
    bool ret = true;
    for (u32 i = 0; i < mChannelMgrCount; i++) {
        TChannelMgr* mgr = mChannelMgrs[i];
        if (mgr) {
            if (!mgr->noteOff(a, b)) {
                ret = false;
            }
        }
    }

    return ret;
}

bool JASTrack::checkNoteStop(u32 channel) const {
    for (u32 i = 0; i < mChannelMgrCount; i++) {
        TChannelMgr* mgr = mChannelMgrs[i];
        if (mgr) {
            if (mgr->mChannels[channel]) {
                return false;
            }
        }
    }

    return true;
}

void JASTrack::overwriteOsc(JASChannel* channel) {
    for (u32 i = 0; i < 2; i++) {
        if (mOscParam[i].mTable != nullptr) {
            channel->setOscInit(i, mOscParam + i);
        }
    }
}

void JASTrack::updateTimedParam() {
    for (u32 i = 0; i < 6; i++) {
        if (mMoveParam.array[i].mCount) {
            mMoveParam.array[i].mValue += (mMoveParam.array[i].mTarget - mMoveParam.array[i].mValue) / mMoveParam.array[i].mCount;
            mMoveParam.array[i].mCount--;
        }
    }
}

void JASTrack::updateTrack(f32 num) {
    updateTempo();
    for (u32 i = 0; i < mChannelMgrCount; i++) {
        TChannelMgr* mgr = mChannelMgrs[i];
        if (mgr) {
            f32 fr8 = mMoveParam.array[0].mValue;
            fr8 *= fr8;
            f32 fr9 = 1.0f;
            f32 fra = mMoveParam.array[1].mValue * mBendSense * 0.333333343267f;
            f32 frb = (mMoveParam.array[3].mValue - 0.5f) * mPanPower;
            f32 frc = mMoveParam.array[2].mValue;
            f32 frd = mMoveParam.array[4].mValue;
            JASSoundParams* params = mgr->mSoundParams;
            if (params) {
                fr8 *= params->mVolume;
                fr9 *= params->mPitch;
                frb += params->mPan - 0.5f;
                frc += params->mFxMix;
                frd += params->mDolby;
            }

            frb *= num;
            if (!mParent) {
                mgr->mParams.mVolume = fr8;
                mgr->mParams.mPitch = fr9;
                mgr->mParams.mPan = frb;
                mgr->mParams.mFxMix = frc;
                mgr->mParams.mDolby = frd;
                mgr->mParams._8 = fra;
            } else {
                TChannelMgr* mgrParent = mParent->mChannelMgrs[i];
                if (!mgrParent) {
                    mgrParent = mParent->mChannelMgrs[0];
                }

                mgr->mParams.mVolume = mgrParent->mParams.mVolume * fr8;
                mgr->mParams.mPitch = mgrParent->mParams.mPitch * fr9;
                mgr->mParams.mPan = mgrParent->mParams.mPan - 0.5f + frb;
                mgr->mParams.mFxMix = mgrParent->mParams.mFxMix + frc;
                mgr->mParams.mDolby = mgrParent->mParams.mDolby + frd;
                mgr->mParams._8 = mgrParent->mParams._8 + fra;
            }

            mgr->mParams.mPan += 0.5f;
        }
    }
}

void JASTrack::updateTempo() {
    if (!mParent) {
        f32 rate = JASDriver::getDacRate();
        mSampleInterval = mTempoRate * (1.33333337307f * (mTimebase * mTempo) / rate);
    } else {
        mTempo = mParent->mTempo;
        mTimebase = mParent->mTimebase;
        mSampleInterval = mParent->mSampleInterval;
    }
}

void JASTrack::updateSeq(bool update, f32 num) {
    if (!update) {
        update = mInvalidateSeq;
    }

    mInvalidateSeq = false;
    if (update) {
        updateTrack(num);
    }

    num *= mPanPower;
    for (int i = 0; i < 0x10; i++) {
        JASTrack* child = mChildren[i];
        if (child && child->mStatus == 1) {
            child->updateSeq(update, num);
        }
    }
}

u32 JASTrack::seqTimeToDspTime(f32 seqTime) {
    if (mIsDirectlyPlayed) {
        seqTime /= mSampleInterval;
    } else {
        seqTime *= 120.0f / mTimebase;
        seqTime *= JASDriver::getSubFrames() / 10.0f;
    }

    return seqTime;
}

void JASTrack::setParam(u32 param, f32 value, u32 b) {
    MoveParam_& timed = mMoveParam.array[param];
    timed.mTarget = value;
    if (!b) {
        timed.mValue = timed.mTarget;
    }

    timed.mCount = b;
}

void JASTrack::noteOffAll(u16 a) {
    for (u32 i = 0; i < 8; i++) {
        noteOff((u8)i, a);
    }

    for (int i = 0; i < 0x10; i++) {  // Probably a template
        JASTrack* child = mChildren[i];
        if (child && child->mStatus == 1) {
            child->noteOffAll(a);
        }
    }
}

void JASTrack::mute(bool isMute) {
    mIsMute = isMute;
    if (!isMute) {
        return;
    }

    noteOffAll(10);
}

void JASTrack::setOscScale(u32 a, f32 scale) {
    mOscParam[a].mScale = scale;
}

void JASTrack::setOscTable(u32 a, const JASOscillator::Point* point) {
    mOscParam[a].mTable = point;
    if (a == 0) {
        return;
    }

    mOscParam[a].rel_table = 0;
}

void JASTrack::setOscAdsr(s16 attack, s16 delay, s16 sustain, s16 release, u16 e) {
    memcpy(mOscParam, &sEnvOsc, 0x18);
    mOscPoint[0]._2 = attack;
    mOscParam[0].mTable = mOscPoint;
    mOscPoint[1]._2 = delay;
    mOscPoint[2]._2 = sustain;
    mOscPoint[2]._4 = release;
    mDirectRelease = e;
}

// 3DS: the coefficients are not kept, mFIR holds the NW4C state (see the top of the file).
void JASTrack::setFIR(const s16* FIRFilter) {
    mFilterMode &= 0x20;
    mFilterMode |= 8;
}

void JASTrack::setIIR(const s16* IIRFilter) {
    for (u32 i = 0; i < 8; i++) {
        mIIR[i] = IIRFilter[i];
    }

    mFilterMode |= 0x20;
}

u16 JASTrack::readPortSelf(u32 port) {
    return mTrackPort.readImport(port);
}

void JASTrack::writePortSelf(u32 port, u16 value) {
    mTrackPort.writeExport(port, value);
}

// 3DS: the port is also the NW4C sequence's local variable; a port written before the player
// starts is passed on when it starts (seqMain).
void JASTrack::writePort(u32 port, u16 value) {
    mTrackPort.writeImport(port, value);
    if (trackPlayer(this) >= 0) {
        nw4cPlayerWriteVariable(trackPlayer(this), port, (s16)value);
    }
}

u16 JASTrack::readPort(u32 port) {
    return mTrackPort.readExport(port);
}

void JASTrack::setChannelPauseFlag(bool pauseFlag) {
    for (int i = 0; i < mChannelMgrCount; i++) {
        TChannelMgr* mgr = mChannelMgrs[i];
        if (mgr) {
            mgr->setPauseFlag(pauseFlag);
        }
    }

    for (int i = 0; i < 0x10; i++) {
        JASTrack* child = mChildren[i];
        if (child) {
            child->setChannelPauseFlag(pauseFlag);
        }
    }
}

void JASTrack::pause(bool pauseFlag) {
    if (mPauseFlag != pauseFlag) {
        mPauseFlag = pauseFlag;
        setChannelPauseFlag(pauseFlag);
        mSeqCtrl.interrupt((JASSeqCtrl::IntrType)!pauseFlag);
    }
}

s32 JASTrack::getTransposeTotal() const {
    if (mParent) {
        return mParent->getTransposeTotal() + mTranspose;
    } else {
        return mTranspose;
    }
}

bool JASTrack::isMute() const {
    bool ret;
    if (mParent) {
        ret = false;
        if (mIsMute || mParent->isMute()) {
            ret = true;
        }
    } else {
        ret = mIsMute;
    }

    return ret;
}

void JASTrack::setTempo(u16 tempo) {
    mTempo = tempo;
    mInvalidateSeq = true;
    updateTempo();
}

void JASTrack::setTempoRate(f32 rate) {
    mTempoRate = rate;
    mInvalidateSeq = true;
    updateTempo();
}

void JASTrack::setTimebase(u16 timebase) {
    mTimebase = timebase;
    mInvalidateSeq = true;
    updateTempo();
}

void JASTrack::updateChannel(JASChannel* channel, JASDsp::TChannel* dspChannel) {
    channel->setVibrate(mVibDepth, mVibPitch);
    channel->setTremolo(mTremDepth, mTremPitch);
    if (mFilterMode & 0x20) {
        dspChannel->setIIRFilterParam(mIIR);
    }

    if (mFilterMode & 0x1F) {
        dspChannel->setFIR8FilterParam(mFIR);
    }

    dspChannel->setFilterMode(mFilterMode);
    dspChannel->setDistFilter(32767.0f * mMoveParam.params.distFilter.mValue);
}

void JASTrack::channelUpdateCallback(u32 a, JASChannel* channel, JASDsp::TChannel* dspChannel, void* data) {
    TChannelMgr* mgr = (TChannelMgr*)data;
    JASTrack* track = mgr->mTrack;
    switch (a) {
    case 0:
    case 1:
        channel->setParams(mgr->mParams);
        track->updateChannel(channel, dspChannel);
        break;
    case 3:
        channel->release(0);
        channel->free();
        mgr->mChannels[0] = nullptr;
        break;
    case 2:
        for (u32 i = 0; i < 8; i++) {
            if (channel == mgr->mChannels[i]) {
                mgr->mChannels[i] = nullptr;
                return;
            }
        }

        break;
    }
}

s32 JASTrack::getChannelCount() const {
    JASCriticalSection lock;
    s32 count = 0;
    for (s32 i = 0; i < mChannelMgrCount; i++) {
        if (mChannelMgrs[i]) {
            for (s32 j = 0; j < 8; j++) {
                if (mChannelMgrs[i]->mChannels[j]) {
                    count++;
                }
            }
        }
    }

    return count;
}

JASTrack* JASTrack::getRootTrack() {
    JASTrack *next, *parent = this;
    for (; next = parent->mParent; parent = next)
        ;
    return parent;
}

int JASTrack::tickProc() {
    if (mPauseFlag) {
        return 0;
    }

    int succ = mSeqCtrl.tickProc(this);
    updateTimedParam();
    mInvalidateSeq = true;
    if (succ < 0) {
        return -1;
    }

    for (int i = 0; i < 0x10; i++) {
        JASTrack* child = mChildren[i];
        if (child && child->mStatus == 1) {
            if (child->tickProc() < 0) {
                getRootTrack()->updateSeq(false, 1.0f);
                child->close();
                if (child->mIsOwnedByParent) {
                    delete child;
                    mChildren[i] = nullptr;
                }
            }
        }
    }

    return 0;
}

// ##############################################################################################
// # 3DS: a root track's sub-frame                                                              #
// #                                                                                            #
// # The first time, the NW4C player starts, with the ports the game wrote while the sound was  #
// # still loading. Then the player gets JAudio's mix every sub-frame. Like JAudio's tracks,   #
// # the track closes as soon as its sequence has ended (its last notes fade out on their own)  #
// # or JAudio stopped it (the notes are released). A music's BMS runs first, as the decomp's   #
// # seqMain ran it, and the track closes when both have ended.                                 #
// #                                                                                            #
// # Old 3DS: the 7 sub-frames of a sound buffer run in one go in the audio thread, so the      #
// # game cannot change the mix between them. It is passed on in the first one, and in a later  #
// # one only when something here changed it: the player started, a track opened or closed, or  #
// # the BMS stepped. The player keeps the values it has (nw4c_seq.c, mailboxes).               #
// ##############################################################################################
s32 JASTrack::seqMain() {
    if (mIsStopped) {
        updateSeq(true, 1.0f);
        close();
        return -1;
    }
    bool sendMix = !OLD3DS_LIGHT_MODE() || !mFIR[1] ||
                   JASAudioThread::getDSPSyncCount() == (int)JASDriver::getSubFrames();
    if (mFIR[3] == BMS_RUNNING) {
        while (mPlaytime >= 1.0f) {
            sendMix = true;
            mPlaytime -= 1.0f;
            if (tickProc() < 0) {
                mFIR[3] = BMS_ENDED;
                break;
            }
        }
        mPlaytime += mSampleInterval;
        updateSeq(false, 1.0f);
    }
    bool bms = mFIR[3] == BMS_RUNNING;
    if (!mFIR[1]) {
        mFIR[1] = 1;
        JASTrack* group = getChild(0);
        bool music = group != nullptr && group->mFIR[2] == 0;  // a JAISeq's tree (childFor): the music
        int handle = trackSound(this) >= 0 ? nw4cPlayerStart(trackSound(this), music) : -1;
        mSkipSample = (u32)(handle + 1);
        for (u32 port = 0; handle >= 0 && port < JASTrackPort::MAX_PORTS; port++) {
            if (mTrackPort.checkImport(port)) {
                nw4cPlayerWriteVariable(handle, port, (s16)mTrackPort.get(port));
            }
        }
    }

    int handle = trackPlayer(this);
    u32 open = handle >= 0 ? nw4cPlayerTracks(handle) : 0;
    if (open == 0) {
        mSkipSample = 0;  // ended: nothing to stop
        if (bms) {
            return 0;
        }
        close();
        return -1;
    }

    if (!sendMix && (u16)mFIR[4] == open) {
        return 0;
    }
    mFIR[4] = (s16)open;

    // With a BMS, the filters are its own (for its silent notes) and the tracks' state is the
    // BMS's: the BMS opens and closes them as on the Wii.
    f32 volume, pitch, pan, fxmix;
    mixOf(this, &volume, &pitch, &pan, &fxmix);
    bool withBms = mFIR[3] != 0;
    nw4cPlayerSetMix(handle, volume, pitch, pan, fxmix, mTempoRate * rhythmTempoRate(this), mPauseFlag, mIsMute,
                     withBms ? NW4C_FILTER_OFF : cutoffOf(this));
    for (int n = 0; n < NW4C_TRACKS; n++) {
        bool isOpen = (open >> n) & 1;
        JASTrack* child = childFor(this, n, isOpen && !withBms);
        if (child == nullptr) {
            continue;
        }
        if (isOpen && !withBms) {
            child->mStatus = STATUS_RUN;
        }
        mixOf(child, &volume, &pitch, &pan, &fxmix);
        nw4cPlayerSetTrackMix(handle, n, volume, pitch, pan, fxmix, child->mIsMute, withBms ? NW4C_FILTER_OFF : cutoffOf(child));
    }
    return 0;
}

s32 JASTrack::TList::cbSeqMain(void* pSelf) {
    static_cast< JASTrack::TList* >(pSelf)->seqMain();
    return 0;
}

void JASTrack::TList::append(JASTrack* pTrack) {
    if (!mCallbackRegistered) {
        if (!JASDriver::registerSubFrameCallback(cbSeqMain, this)) {
            return;
        }

        mCallbackRegistered = true;
    }

    mTracks.Push_back(pTrack);
}

void JASTrack::TList::seqMain() {
    // 3DS: profile timing (SysTimer3DS.hpp, type 71 the tracks, 72 the ME notes).
    SysPhase3DS phase3DS;
    phase3DS.next(71);
    iterator iter, next;
    for (iter = mTracks.begin(); iter != mTracks.end(); iter = next) {
        next = iter;
        ++next;
        if (iter->seqMain() < 0) {
            mTracks.Remove(*iter);
            if (iter->mIsOwnedByParent) {
                delete *iter;
            }
        }
    }

    // 3DS: the ME melodies' notes (snd/JASChannel.cpp) pass their mix on. The engine's
    // sub-frame (nw4cTick) runs on the sound mixer's core, in the mixing of this sub-frame
    // (rvl/dsp.cpp, mixJob), after the tracks gave it their mix. It also runs with no track
    // left, for the notes still fading out. The caches are logged every 10 seconds.
    phase3DS.next(72);
    nw4cChannelsUpdate();
    static u32 sSubFrames;
    if (++sSubFrames % 4000 == 0) {
        hostNw4cLogStats();
    }
}

JASTrack::TChannelMgr::TChannelMgr(JASTrack* track) : mParams(), mSoundParams(), mTrack(track) {
    for (u32 i = 0; i < 8; i++) {
        mChannels[i] = nullptr;
    }

    for (u32 i = 0; i < 8; i++) {
        _38[i] = 0;
    }
}

void JASTrack::TChannelMgr::init() {
    mSoundParams = nullptr;
    mParams.init();
    for (u32 i = 0; i < 8; i++) {
        mChannels[i] = nullptr;
    }

    for (u32 i = 0; i < 8; i++) {
        _38[i] = 0;
    }
}

void JASTrack::TChannelMgr::releaseAll() {
    for (int i = 0; i < 8; i++) {
        JASChannel* channel;
        if ((channel = mChannels[i])) {
            channel->release(0);
            channel->free();
            mChannels[i] = nullptr;
        }
    }
}

bool JASTrack::TChannelMgr::noteOff(u32 a, u16 b) {
    JASChannel* channel = mChannels[a];
    if (!channel) {
        return false;
    }

    if (b == 0) {
        channel->release(0);
    } else {
        channel->release(b);
    }

    channel->free();
    mChannels[a] = nullptr;
    return true;
}

void JASTrack::TChannelMgr::setPauseFlag(bool flag) {
    for (int i = 0; i < 8; i++) {
        JASChannel* channel = mChannels[i];
        if (channel) {
            channel->setPauseFlag(flag);
        }
    }
}
