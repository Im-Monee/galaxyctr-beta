// JAUSeqCollection for the 3DS: the decomp's src/JSystem/JAudio2/JAUSeqCollection.cpp, but the
// sound effects' sequences come from the NW4C engine (getSeqData at the end).
// Replaces the decomp's file in the 3DS build (tools/3ds/configure.py).

#include "JSystem/JAudio2/JAUSeqCollection.hpp"
#include "nw4c_game.hpp"

JAUSeqCollection::JAUSeqCollection() {
    mCollectionData = nullptr;
}

void JAUSeqCollection::init(void const* param_0) {
    mCollectionData = (const JAUSeqCollectionData*)param_0;

    if (mCollectionData->magic[0] != 'S' || mCollectionData->magic[1] != 'C') {
        mCollectionData = nullptr;
        return;
    }

    mGroupNum = mCollectionData->mGroupNum;
    mFileSize = mCollectionData->mFileSize;
    mSoundTableOffsets = &mCollectionData->mSoundTableOffsets;
}

bool JAUSeqCollection::getSeqData(int groupId, int waveId, JAISeqData* pSeqData) {
    if (groupId >= mGroupNum) {
        return false;
    }

    u32 offset = mSoundTableOffsets[groupId];
    JAUSeqCollectionSoundTable* pSoundTable = (JAUSeqCollectionSoundTable*)((u8*)mCollectionData + offset);

    if (waveId >= pSoundTable->mWaveNum) {
        return false;
    }

    pSeqData->set((void*)mCollectionData, pSoundTable->mWaveSeqOffsets[waveId]);
    return true;
}

bool JAUSeqCollection::getSeqDataRegion(JAISeqDataRegion* pSeqDataRegion) {
    if (isValid()) {
        pSeqDataRegion->addr = (u8*)mCollectionData;
        pSeqDataRegion->size = mFileSize;
        return true;
    }

    return false;
}

JAUSeqDataMgr_SeqCollection::JAUSeqDataMgr_SeqCollection() {
    user_ = nullptr;
}

bool JAUSeqDataMgr_SeqCollection::setSeqDataUser(JAISeqDataUser* pSeqDataUser) {
    user_ = pSeqDataUser;
    return true;
}

int JAUSeqDataMgr_SeqCollection::releaseSeqData() {
    if (user_) {
        JAISeqDataRegion region;
        getSeqDataRegion(&region);
        int result = user_->releaseSeqData(region);
        return result;
    }
    return 2;
}

// ##############################################################################################
// # 3DS: the sound effects' sequences come from the NW4C archive                               #
// #                                                                                            #
// # The rest of this file is the decomp's. Here the answer is the NW4C engine's: "loading"    #
// # until the sound's sequence, banks and waves are in memory, then the marker that            #
// # snd/JASTrack.cpp plays (nw4c_game.cpp).                                                    #
// ##############################################################################################
JAUSeqDataMgr_SeqCollection::SeqDataReturnValue JAUSeqDataMgr_SeqCollection::getSeqData(JAISoundID soundId, JAISeqData* pSeqData) {
    return (SeqDataReturnValue)nw4cGamePrepare(soundId, pSeqData);
}

JAUSeqDataMgr_SeqCollection::~JAUSeqDataMgr_SeqCollection() {
}
