// The game's side of the NW4C engine: JAudio sound IDs to archive sounds (nw4c_game.hpp).
//
// The archive names its sounds with the game's JAudio names, so an ID becomes its name through
// the game's own name table (AudSoundNameConverter, as snd/JASAramStream.cpp does for the
// streams) and the name an archive sound. The table is a list, so the answers are kept in a
// small hash table: JAISe asks every frame while a sound loads.

#include "nw4c_game.hpp"
#include "Game/AudioLib/AudSoundNameConverter.hpp"
#include "JSystem/JAudio2/JAISeqDataMgr.hpp"
#include "host.h"
#include "nw4c/nw4c.h"

const char gNw4cSeqMarker[8] = "NW4CSEQ";

namespace {
    const int CACHE_SIZE = 4096;  // a power of two, more than the 3461 JAudio sounds

    struct CacheEntry {
        u32 id;
        s16 sound;  // -1: no archive sound
        u8 used;
    };

    CacheEntry sCache[CACHE_SIZE];

    int lookUp(u32 id) {
        const AudSoundNameConverter* names = AudSingletonHolder< AudSoundNameConverter >::get();
        const Nw4cArchive* archive = hostNw4cArchive();
        if (names == nullptr || names->mSoundNameData == nullptr || archive == nullptr) {
            return -1;
        }
        for (s32 i = 0; i < names->mNumItems; i++) {
            if ((u32)names->mSoundNameData[i].mID == id) {
                return nw4cFindSound(archive, names->mSoundNameData[i].mName);
            }
        }
        return -1;
    }
}  // namespace

int nw4cSoundForId(JAISoundID id) {
    u32 key = (u32)id;
    u32 slot = (key * 2654435761u) & (CACHE_SIZE - 1);
    for (int probe = 0; probe < CACHE_SIZE; probe++, slot = (slot + 1) & (CACHE_SIZE - 1)) {
        CacheEntry& e = sCache[slot];
        if (e.used && e.id == key) {
            return e.sound;
        }
        if (!e.used) {
            int sound = lookUp(key);
            e.id = key;
            e.sound = (s16)sound;
            e.used = 1;
            if (sound < 0) {
                hostLog("nw4c: sound %08lX has no NW4C sequence\n", (unsigned long)key);
            }
            return sound;
        }
    }
    return lookUp(key);
}

int nw4cGamePrepare(JAISoundID id, JAISeqData* pData) {
    if (id.isAnonymous() || !hostNw4cInit()) {
        return 0;
    }
    int sound = nw4cSoundForId(id);
    if (sound < 0) {
        return 0;
    }
    int result = hostNw4cPrepare(sound);
    if (result == 2) {
        pData->set(gNw4cSeqMarker, (u32)sound);
    }
    return result;
}
