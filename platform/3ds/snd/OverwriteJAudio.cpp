// ##############################################################################################
// # The game's JAudio overrides, without JAudio's waves (replaces                              #
// # src/Game/AudioLib/OverwriteJAudio.cpp, configure.py)                                       #
// #                                                                                            #
// # The game overrides four JAudio functions here. With NW4C audio no JAudio wave is played    #
// # any more: the ME melodies' notes are NW4C direct notes (snd/JASChannel.cpp) on the ME      #
// # instruments' bank of Galaxy.bcsar, which has its own waves. So, against the original:     #
// #                                                                                            #
// #   JASBank::noteOn      still reads the JAudio instrument (getInstParam: volume, pan, echo,  #
// #                        envelope, release), which is in the bank file, but no longer looks  #
// #                        for its wave: no wave bank, no wave handle, no wave in ARAM. The key #
// #                        is the note itself relative to JASWaveInfo's default base key (60),  #
// #                        so the bridge (mKey + mWaveInfo.mBaseKey) gives NW4C the note, which #
// #                        picks the region of the right wave. The pitch is the instrument's,   #
// #                        without the wave's sample rate (NW4C's bank has it).                 #
// #   JASWaveArc::load     reads nothing: a wave archive takes 32 bytes of the ARAM heap, so    #
// #                        erasing it still frees it and calls onEraseDone as before, and is    #
// #                        marked loaded at once (onLoadDone), so the scenes that wait for     #
// #                        their waves (JAUSectionHeap, AudSceneMgr) go on.                     #
// #   JASTrack::channelStart and JASWaveArc::setFileName are as in the original.               #
// #                                                                                            #
// # With no wave read, the 14 MB of dummy ARAM the Wii reserves for them (AudParams.cpp,       #
// # GameSystem.cpp, HeapMemoryWatcher.cpp) hold only these placeholders and the streams'       #
// # unused blocks (AudSystem.cpp, JAUStreamStaticAramMgr).                                     #
// ##############################################################################################

#include "Game/AudioLib/AudUtil.hpp"
#include "Game/Util/FileUtil.hpp"
#include <JSystem/JAudio2/JASAiCtrl.hpp>
#include <JSystem/JAudio2/JASBankTable.hpp>
#include <JSystem/JAudio2/JASBasicBank.hpp>
#include <JSystem/JAudio2/JASBasicInst.hpp>
#include <JSystem/JAudio2/JASChannel.hpp>
#include <JSystem/JAudio2/JASMutex.hpp>
#include <JSystem/JAudio2/JASTrack.hpp>
#include <JSystem/JAudio2/JASWaveArcLoader.hpp>
#include <JSystem/JSupport/JSupport.hpp>
#include <cstring>

extern "C" void hostLog(const char* fmt, ...);

JASChannel* JASBank::noteOn(JASBank const* pBank, int progNo, u8 pitch, u8 velocity, u16 priority, JASChannel::Callback pCallback,
                            void* pChannelMgr) {
    if (progNo >= 0xf0) {
        return noteOnOsc(progNo - 0xf0, pitch, velocity, priority, pCallback, pChannelMgr);
    }

    if (pBank == nullptr) {
        return nullptr;
    }

    JASInstParam params;
    if (!pBank->getInstParam(progNo, pitch, velocity, &params)) {
        return nullptr;
    }

    JASChannel* channel = new JASChannel(pCallback, pChannelMgr);
    if (!channel) {
        return nullptr;
    }

    channel->setPriority(priority);
    channel->mChannelType = params.mChannelType;
    channel->setBankDisposeID(pBank);
    channel->setInitPitch(params.mPitch);
    // Every instrument and drum: NW4C's bank maps the played note to its wave and pitch.
    channel->setKey(pitch - channel->mWaveInfo.mBaseKey);
    channel->setInitVolume(params.mVolume);
    channel->setVelocity(velocity);
    channel->setInitPan(params.mPan);
    channel->setInitFxmix(params.mFxMix);
    channel->setInitDolby(params.mDolby);
    for (u32 i = 0; i < params.mNumOscillators; i++) {
        channel->setOscInit(i, params.mOscillatorData[i]);
    }
    channel->setDirectRelease(params.mDirectRelease);
    if (!channel->play()) {
        return nullptr;
    }
    return channel;
}

JASChannel* JASTrack::channelStart(JASTrack::TChannelMgr* pChannelMgr, u32 pitch, u32 velocity, u32 updateTimer) {
    JASBank* bank = nullptr;
    if (mBankTable != nullptr) {
        bank = mBankTable->getBank(mBankNumber);
    }

    JASChannel* channel = JASBank::noteOn(bank, mProgNumber, pitch, velocity, mNoteOnPrio | mReleasePrio << 8, channelUpdateCallback, pChannelMgr);
    if (channel == nullptr) {
        // 3DS port: a track whose bank is missing (not registered) only drops its notes; the
        // check below calls through the null bank. Logged for the audio work.
        if (bank == nullptr) {
            static int sReports;
            if (sReports < 8) {
                sReports++;
                hostLog("audio: no bank %lu for a track (table %p)\n", static_cast< unsigned long >(mBankNumber), mBankTable);
            }
            return nullptr;
        }
        if (AudUtil::isProperCurrentStageOrAudioDebugMode()) {
            JASInstParam params;
            if (!bank->getInstParam(mProgNumber, JSULoByte(pitch), JSULoByte(velocity), &params)) {
                return nullptr;
            }

            JASWaveBank* waveBank = bank->getWaveBank();
            if (!waveBank) {
                return nullptr;
            }

            JASWaveHandle* waveHandle = waveBank->getWaveHandle(params._18);
            if (!waveHandle) {
                return nullptr;
            }

            const JASWaveInfo* waveInfo = waveHandle->getWaveInfo();
            if (!waveInfo) {
                return nullptr;
            }

            int wavePtr = waveHandle->getWavePtr();
            if (!wavePtr) {
                return nullptr;
            }
        }
        return nullptr;
    }

    channel->setUpdateTimer(updateTimer);
    channel->setSkipSamples(mSkipSample);
    channel->setVibrateDelay(mVibDelay);
    channel->setTremoloDelay(mTremDelay);
    channel->setParams(pChannelMgr->mParams);

    for (u32 i = 0; i < 6; i++) {
        channel->setMixConfig(i, mMixConfig[i]);
    }

    overwriteOsc(channel);
    if (mDirectRelease != 0) {
        channel->setDirectRelease(mDirectRelease);
    }

    return channel;
}

void JASWaveArc::setFileName(const char* pName) {
    char* currentDir = JASWaveArcLoader::getCurrentDir();
    size_t length = strlen(currentDir);
    length = length + strlen(pName);
    char* path = new (JASKernel::getSystemHeap(), -4) char[length + 1];
    strcpy(path, currentDir);
    strcat(path, pName);
    path[length] = '\0';

    #if (VERSION == RMGJ01 || VERSION == RMGE01 || VERSION == RMGP01)
    const char* fileName = path;
    #else
    char fileName[256];
    MR::makeFileNameConsideringLanguage(fileName, sizeof(fileName), path);
    #endif

    int entryNum = DVDConvertPathToEntrynum(fileName);
    // 3DS: logged, for the port's diagnostics (sdmc:/smg/log.txt).
    if (entryNum < 0) {
        hostLog("audio: wave archive file not found: %s\n", fileName);
    }
    delete[] path;
    if (entryNum < 0) {
        return;
    }
    setEntryNum(entryNum);
}

// The 32 bytes a wave archive takes in the ARAM heap instead of its file.
static const u32 kWaveArcPlaceholder = 32;

bool JASWaveArc::load(JASHeap* pHeap) {
    if (mEntryNum < 0) {
        hostLog("audio: wave archive without a file asked to load\n");
        return false;
    }

    u32 serial;
    {
        JASMutexLock mutexLock(&mMutex);
        if (mStatus != 0) {
            hostLog("audio: wave archive %ld asked to load in state %ld\n", static_cast< long >(mEntryNum), static_cast< long >(mStatus));
            return false;
        }

        if (pHeap == nullptr) {
            pHeap = JASWaveArcLoader::getRootHeap();
        }

        if (mHeap.alloc(pHeap, kWaveArcPlaceholder) == false) {
            hostLog("audio: wave archive %ld: no room in the ARAM heap\n", static_cast< long >(mEntryNum));
            return false;
        }

        // As sendLoadCmd, then at once what loadToAramCallback does once the file is read.
        _48 = 0;
        mStatus = 1;
        serial = ++_58;
    }
    if (loadSetup(serial)) {
        onLoadDone();
    }
    return true;
}

JASInstParam::JASInstParam()
    : mChannelType(JASChannel::CH_WAVE), _18(0), mOscillatorData(nullptr), mNumOscillators(0), _24(false), mDirectRelease(0) {
}
