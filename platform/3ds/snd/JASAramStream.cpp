// JASAramStream for the 3DS: the game's streamed music from the NW4C stream files.
//
// Replaces src/JSystem/JAudio2/JASAramStream.cpp in the 3DS build (tools/3ds/configure.py).
// JAIStream (the JAudio side that decides which music plays, its volume, pan and pause) drives
// this class exactly as before; instead of reading the disc's AST file into the Wii's ARAM and
// playing it through JASChannel and the emulated Wii DSP, the stream plays from its .bcstm file
// on the 3DS DSP's ADPCM channels (platform/3ds/host/stream.c).
//
// The music to play is found by name: the JAudio sound ID of the JAIStream (the callback data
// JAIStream passes to init) becomes its JAudio name through the game's own name table
// (AudSoundNameConverter), and the name an entry of the NW4C archive (host/bcsar.c).
//
// The callbacks keep JAudio's meaning (and the decomp's names): CB_STOP (1) when the stream is
// ready to start, CB_START (0) when it has finished and JAIStream may let it go. They are sent
// from a JASDriver sub-frame callback, on the game side, like the original. _0B8 (playing
// sample) and _0C4 (loops completed) are kept up to date for the rhythm sync
// (AudBgmTempoAdjuster::beatProc reads them).

#include "JSystem/JAudio2/JASAramStream.hpp"
#include "Game/AudioLib/AudSoundNameConverter.hpp"
#include "JSystem/JAudio2/JAISound.hpp"
#include "JSystem/JAudio2/JAIStream.hpp"
#include "JSystem/JAudio2/JASDriverIF.hpp"
#include "host.h"
#include "SysTimer3DS.hpp"

#include <cstring>

JASTaskThread* JASAramStream::sLoadThread;
u8* JASAramStream::sReadBuffer;
u32 JASAramStream::sBlockSize;
u32 JASAramStream::sChannelMax;
bool UNK_BOOL_A;
bool UNK_BOOL_B;

// ##############################################################################################
// # Fields used by this version                                                                #
// #                                                                                            #
// # The class keeps the decomp's layout (JAIStream holds it by value); this file gives some   #
// # of its fields a meaning of its own:                                                        #
// #   _108  host stream id + 1 (0: none)                                                       #
// #   _0AC  CB_STOP (ready) sent                                                               #
// #   _0AD  stream failed to open: report ready, then finished                                 #
// #   _0C0  started                                                                            #
// #   _114  CB_START (finished) sent                                                           #
// #   _0B8, _0C4  position and loops, as in the original                                       #
// ##############################################################################################
namespace {
    const int LIVE_MAX = 4;
    JASAramStream* sLive[LIVE_MAX];

    void addLive(JASAramStream* stream) {
        for (int i = 0; i < LIVE_MAX; i++) {
            if (sLive[i] == stream) {
                return;
            }
        }
        for (int i = 0; i < LIVE_MAX; i++) {
            if (sLive[i] == nullptr) {
                sLive[i] = stream;
                return;
            }
        }
        OSReport("stream: more than %d live streams\n", LIVE_MAX);
    }

    void removeLive(JASAramStream* stream) {
        for (int i = 0; i < LIVE_MAX; i++) {
            if (sLive[i] == stream) {
                sLive[i] = nullptr;
            }
        }
    }

    // The JAudio name of a sound ID, from the game's name table; nullptr when unknown.
    const char* soundName(JAISoundID id) {
        const AudSoundNameConverter* names = AudSingletonHolder< AudSoundNameConverter >::get();
        if (names == nullptr || names->mSoundNameData == nullptr) {
            return nullptr;
        }
        for (s32 i = 0; i < names->mNumItems; i++) {
            if ((u32)names->mSoundNameData[i].mID == (u32)id) {
                return names->mSoundNameData[i].mName;
            }
        }
        return nullptr;
    }
}  // namespace

// ##############################################################################################
// # The sub-frame poll                                                                         #
// #                                                                                            #
// # For every live stream: sends the volume, pan and pitch JAIStream set, copies back the     #
// # position, reports "ready" once the read-ahead has the first blocks, and "finished" (then  #
// # closes the host stream) when it has played out or was stopped.                           #
// ##############################################################################################
static s32 pollStreams(void*) {
    // 3DS: profile timing (SysTimer3DS.hpp, type 73).
    SysTimer3DS timer3DS(73);
    for (int i = 0; i < LIVE_MAX; i++) {
        JASAramStream* s = sLive[i];
        if (s != nullptr) {
            s->channelProc();
        }
    }
    return 0;
}

s32 JASAramStream::channelProc() {
    int id = (int)_108 - 1;
    int status = HOST_STREAM_FINISHED;
    if (id >= 0) {
        for (int c = 0; c < CHANNEL_MAX; c++) {
            hostStreamSetParams(id, c, mVolume * mChannelVolume[c], mChannelPan[c], mPitch);
        }
        unsigned position, loops;
        status = hostStreamStatus(id, &position, &loops);
        _0B8 = position;
        _0C4 = loops;
        if (status == HOST_STREAM_FAILED) {
            // Its file could not be read: from here on like a sound with no file (prepare).
            hostStreamClose(id);
            _108 = 0;
            id = -1;
            _0AD = true;
            status = HOST_STREAM_FINISHED;
        }
    } else if (!_0AD) {
        return 0;
    }

    if (!_0AC && status != HOST_STREAM_LOADING) {
        _0AC = true;
        if (mCallback != nullptr) {
            mCallback(CB_STOP, this, mCallbackData);  // ready
        }
    }
    // A stream that failed to open finishes as soon as JAIStream starts or cancels it.
    bool finished = status == HOST_STREAM_FINISHED && (id >= 0 || _0C0 || _114 == 2);
    if (finished && _114 != 1) {
        if (id >= 0) {
            hostStreamClose(id);
            _108 = 0;
        }
        _114 = 1;
        _0AD = false;
        removeLive(this);
        StreamCallback callback = mCallback;
        mCallback = nullptr;
        if (callback != nullptr) {
            callback(CB_START, this, mCallbackData);  // finished
        }
    }
    return 0;
}

// ##############################################################################################
// # JAIStream's interface                                                                      #
// ##############################################################################################
void JASAramStream::initSystem(u32 block_size, u32 channel_max) {
    if (sBlockSize != 0) {
        return;
    }
    sBlockSize = block_size;
    sChannelMax = channel_max;
    hostStreamInit();
    hostNw4cInit();  // the archive's index and the NW4C engine, now at startup (host/nw4c_io.c)
    JASDriver::registerSubFrameCallback(pollStreams, nullptr);
}

JASAramStream::JASAramStream() : _0B8(), _0C4(), _0C8(), _114() {
    _0AC = false;
    _0AD = false;
    _0C0 = false;
    _108 = 0;
    mCallback = nullptr;
    mCallbackData = nullptr;
    mChannelNum = 0;
    mVolume = 1.0f;
    mPitch = 1.0f;
    for (int i = 0; i < CHANNEL_MAX; i++) {
        mChannels[i] = nullptr;
        mChannelVolume[i] = 1.0f;
        mChannelPan[i] = 0.5f;
        mChannelFxMix[i] = 0.0f;
        mChannelDolby[i] = 0.0f;
    }
}

void JASAramStream::init(u32 aramAddress, u32 aramSize, StreamCallback i_callback, void* i_callbackData) {
    _148 = aramAddress;  // the ARAM JAIStream reserved: not used, the blocks live in linear memory
    _14C = aramSize;
    _0AC = false;
    _0AD = false;
    _0C0 = false;
    _114 = 0;
    _0B8 = 0;
    _0C4 = 0;
    _108 = 0;
    mChannelNum = 0;
    for (int i = 0; i < CHANNEL_MAX; i++) {
        mChannelVolume[i] = 1.0f;
        mChannelPan[i] = 0.5f;
        mChannelFxMix[i] = 0.0f;
        mChannelDolby[i] = 0.0f;
    }
    mVolume = 1.0f;
    mPitch = 1.0f;
    mCallback = i_callback;
    mCallbackData = i_callbackData;
}

// The music's file comes from its name; the disc's file entry (the AST) is only logged.
bool JASAramStream::prepare(s32 fileEntry, int) {
    JAIStream* owner = (JAIStream*)mCallbackData;
    JAISoundID id = owner != nullptr ? owner->getID() : JAISoundID((u32)-1);
    const char* name = soundName(id);
    char path[160];
    int stream = -1;
    if (name != nullptr && hostBcsarStreamPath(name, path, sizeof(path))) {
        stream = hostStreamOpen(path, name);
    } else {
        OSReport("stream: sound %08lX (%s, file entry %ld) not in the NW4C archive\n", (unsigned long)(u32)id,
                 name != nullptr ? name : "no name", (long)fileEntry);
    }
    if (stream >= 0) {
        _108 = (u32)(stream + 1);
    } else {
        _0AD = true;  // nothing to play: report ready, then finished
    }
    addLive(this);
    return true;
}

bool JASAramStream::start() {
    _0C0 = true;
    if (_108 != 0) {
        hostStreamStart((int)_108 - 1);
    }
    return true;
}

bool JASAramStream::stop(u16 fadeFrames) {
    if (_108 != 0) {
        hostStreamStop((int)_108 - 1, fadeFrames);
    }
    _0C0 = true;
    return true;
}

bool JASAramStream::pause(bool paused) {
    if (_108 != 0) {
        hostStreamPause((int)_108 - 1, paused ? 1 : 0);
    }
    return true;
}

bool JASAramStream::cancel() {
    if (_108 != 0) {
        hostStreamStop((int)_108 - 1, 0);
    }
    if (_114 != 1) {
        _114 = 2;  // cancelled: a failed stream may finish now
    }
    return true;
}

u32 JASAramStream::getBlockSamples() const {
    return 14336;  // the converted .bcstm files' block (8 KB of DSP-ADPCM)
}
