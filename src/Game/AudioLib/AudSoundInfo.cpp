#include "Game/AudioLib/AudSoundInfo.hpp"
#include "Game/AudioLib/AudSystem.hpp"
#include "Game/AudioLib/AudWrap.hpp"
#include <JSystem/JAudio2/JAISound.hpp>
#include <JSystem/JAudio2/JAUSoundTable.hpp>

#ifdef __3DS__
// 3DS: the kind and the switches of the last sounds asked for. Each question walked the table's
// sections and groups 2 times, 101 times a loop. The table never changes once it is loaded.
namespace {
    struct Kept {
        const JAUSoundTable* table;
        u32 id;
        u16 sw;
        u8 kind;
        bool isFound;
    };
    Kept sKept[64];

    const Kept& keptOf(JAISoundID soundID) {
        const JAUSoundTable* const table = JASGlobalInstance< JAUSoundTable >::getInstance();
        const u32 id = soundID;
        Kept& kept = sKept[(id ^ id >> 16) % ARRAY_SIZE(sKept)];
        if (kept.table != table || kept.id != id) {
            const void* const data = table->getData(soundID);
            const u8 kind = table->getTypeID(soundID) & 0xF0;
            const u16 sw = data == nullptr   ? 0
                           : kind == AudSoundInfo::DATA_BGM ? static_cast< const JAUSoundTableBgm* >(data)->mSoundSw
                           : kind == AudSoundInfo::DATA_SE  ? static_cast< const JAUSoundTableSe* >(data)->mSoundSw
                                              : 0;
            kept = {table, id, sw, kind, data != nullptr};
        }
        return kept;
    }

    bool isSwitchOn(JAISoundID soundID, u8 kind, u32 bit) {
        const Kept& kept = keptOf(soundID);
        return kept.isFound && kept.kind == kind && kept.sw >> bit & 1;
    }
};  // namespace
#endif

u16 AudSoundInfo::getSoundSw(JAISoundID soundID) const {
#ifdef __3DS__
    return keptOf(soundID).sw;
#else
    void* data = JASGlobalInstance< JAUSoundTable >::getInstance()->getData(soundID);
    u8 typeID = JASGlobalInstance< JAUSoundTable >::getInstance()->getTypeID(soundID);
    if (data != nullptr) {
        switch (typeID & 0xF0) {
        case DATA_BGM:
            return reinterpret_cast< JAUSoundTableBgm* >(data)->mSoundSw;
        case DATA_SE:
            return reinterpret_cast< JAUSoundTableSe* >(data)->mSoundSw;
        case DATA_STREAM:
            return 0;
        }
    }
    return 0;
#endif
}

bool AudSoundInfo::isLimitNumPlaying(JAISoundID soundID) const {
    s32 numOfPlaying = AudWrap::getSystem()->getNumOfPlaying(soundID);
    u16 sw = (getSoundSw(soundID) >> 3) & 3;
    if (sw == 0) {
        return false;
    }
    return sw <= numOfPlaying;
}

bool AudSoundInfo::isLimitCountPlaying(JAISoundID soundID) const {
    u32 max;
    switch (getSoundSw(soundID) & 0x60) {
    case 0x20:
        max = 1;
        break;
    case 0x40:
        max = 5;
        break;
    case 0x60:
        max = 10;
        break;
    default:
        return false;
    }
    return AudWrap::getSystem()->getPlayCountMin(soundID) < max;
}

u16 AudSoundInfo::getChordResIdBgm(JAISoundID soundID) const {
    void* data = JASGlobalInstance< JAUSoundTable >::getInstance()->getData(soundID);
    u8 typeID = JASGlobalInstance< JAUSoundTable >::getInstance()->getTypeID(soundID);
    if (data != nullptr) {
        switch (typeID & 0xF0) {
        case DATA_BGM:
            return reinterpret_cast< JAUSoundTableBgm* >(data)->mChordResId;
        case DATA_SE:
        case DATA_STREAM:
            return -1;
        }
    }
    return -1;
}

bool AudSoundInfo::isRhythmBgm(JAISoundID soundID) const {
#ifdef __3DS__
    return isSwitchOn(soundID, DATA_BGM, 0);
#else
    void* data = JASGlobalInstance< JAUSoundTable >::getInstance()->getData(soundID);
    u8 typeID = JASGlobalInstance< JAUSoundTable >::getInstance()->getTypeID(soundID);
    if (data != nullptr) {
        switch (typeID & 0xF0) {
        case DATA_BGM:
            return getSoundSw(soundID) & 1;
        case DATA_SE:
        case DATA_STREAM:
            return false;
        }
    }
    return false;
#endif
}

bool AudSoundInfo::isFanfareSe(JAISoundID soundID) const {
#ifdef __3DS__
    return isSwitchOn(soundID, DATA_SE, 8);
#else
    void* data = JASGlobalInstance< JAUSoundTable >::getInstance()->getData(soundID);
    u8 typeID = JASGlobalInstance< JAUSoundTable >::getInstance()->getTypeID(soundID);
    if (data != nullptr) {
        switch (typeID & 0xF0) {
        case DATA_SE:
            return (getSoundSw(soundID) >> 8) & 1;
        case DATA_BGM:
        case DATA_STREAM:
            return false;
        }
    }
    return false;
#endif
}

bool AudSoundInfo::isUseFxMix(JAISoundID soundID) const {
#ifdef __3DS__
    return isSwitchOn(soundID, DATA_SE, 9);
#else
    void* data = JASGlobalInstance< JAUSoundTable >::getInstance()->getData(soundID);
    u8 typeID = JASGlobalInstance< JAUSoundTable >::getInstance()->getTypeID(soundID);
    if (data != nullptr) {
        switch (typeID & 0xF0) {
        case DATA_SE:
            return (reinterpret_cast< JAUSoundTableSe* >(data)->mSoundSw >> 9) & 1;
        case DATA_BGM:
        case DATA_STREAM:
            return false;
        }
    }
    return false;
#endif
}

bool AudSoundInfo::isUseLpf(JAISoundID soundID) const {
#ifdef __3DS__
    return isSwitchOn(soundID, DATA_SE, 10);
#else
    void* data = JASGlobalInstance< JAUSoundTable >::getInstance()->getData(soundID);
    u8 typeID = JASGlobalInstance< JAUSoundTable >::getInstance()->getTypeID(soundID);
    if (data != nullptr) {
        switch (typeID & 0xF0) {
        case DATA_SE:
            return (reinterpret_cast< JAUSoundTableSe* >(data)->mSoundSw >> 10) & 1;
        case DATA_BGM:
        case DATA_STREAM:
            return false;
        }
    }
    return false;
#endif
}
