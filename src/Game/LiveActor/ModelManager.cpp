#include "Game/LiveActor/ModelManager.hpp"
#include "Game/Animation/BckCtrl.hpp"
#include "Game/Animation/BpkPlayer.hpp"
#include "Game/Animation/BrkPlayer.hpp"
#include "Game/Animation/BtkPlayer.hpp"
#include "Game/Animation/BtpPlayer.hpp"
#include "Game/Animation/BvaPlayer.hpp"
#include "Game/Animation/XanimeCore.hpp"
#include "Game/Animation/XanimePlayer.hpp"
#include "Game/Animation/XanimeResource.hpp"
#include "Game/LiveActor/DisplayListMaker.hpp"
#include "Game/System/ResourceHolder.hpp"
#include "Game/Util/ModelUtil.hpp"
#include "Game/Util/MutexHolder.hpp"
#include "Game/Util/ObjUtil.hpp"
#include <JSystem/J3DGraphAnimator/J3DModel.hpp>
#include <cstdio>

// 3DS: what the pose check below needs.
#ifdef __3DS__
#include <JSystem/J3DGraphAnimator/J3DJoint.hpp>
#include <JSystem/J3DGraphAnimator/J3DMaterialAttach.hpp>
#include <JSystem/J3DGraphAnimator/J3DModelData.hpp>
#include <cstring>

extern bool gRvl3DSSkipJointCalc;
extern bool gRvl3DSMaterialAnmsWritten;  // J3DModel.cpp
#endif

#ifdef __OLD3DS__
extern "C" int hostLowMemory(void);
extern const bool* gRvl3DSStillMaterials;             // J3DModel.cpp
bool rvlIsConstantBrk(const J3DAnmTevRegKey* pAnm);  // platform/3ds/rvl/anim_math.cpp
#endif

ModelManager::ModelManager()
    : mBtkPlayer(), mBrkPlayer(), mBtpPlayer(), mBpkPlayer(), mBvaPlayer(), mXanimeResourceTable(), mXanimePlayer(), mModel(), mModelResourceHolder(),
      mDisplayListMaker() {
    // 3DS: the first calculation always runs.
#ifdef __3DS__
    mCalculatedOnce = false;
#endif
#ifdef __OLD3DS__
    memset(mCalculatedAnm, 0, sizeof(mCalculatedAnm));
#endif
}

void ModelManager::update() {
    XanimePlayer* pXanimePlayer = mXanimePlayer;

    if (pXanimePlayer != nullptr) {
        pXanimePlayer->updateBeforeMovement();
        pXanimePlayer->updateAfterMovement();
    }

    if (mBtkPlayer != nullptr) {
        mBtkPlayer->update();
    }

    if (mBrkPlayer != nullptr) {
        mBrkPlayer->update();
    }

    if (mBtpPlayer != nullptr) {
        mBtpPlayer->update();
    }

    if (mBpkPlayer != nullptr) {
        mBpkPlayer->update();
    }

    if (mBvaPlayer != nullptr) {
        mBvaPlayer->update();
    }
}

void ModelManager::calcAnim() {
    // 3DS: a pose that has not changed since the last calculation is not calculated again (CPU
    // time).
#ifdef __3DS__
    const bool unchanged = isPoseUnchanged();
    mCalculatedOnce = true;
    if (unchanged) {
        updateDL(true);
        return;
    }
#endif
    calc();
    updateDL(true);
}

#ifdef __3DS__
// A frame that will not be drawn (LiveActor::calcAnmMtx): no joints and no material values. Only
// what lets the animation advance stays: XanimePlayer::updateAfterMovement moves the frame on once
// calcAnm has cleared this flag. XanimeCore::updateFrame waits for the next real calculation, as a
// freeze of the pose for blending must happen in one. False if the model was never calculated.
// A model with nothing that moves its joints, at the place and scale of its last calculation: the
// joints would come out the same (the observatory's map objects, 2 ms a loop). Its materials are
// still calculated. Records the place and scale otherwise.
bool ModelManager::isPoseUnchanged() {
    J3DModel* model = getJ3DModel();
    const bool same = mCalculatedOnce && memcmp(mCalculatedBaseMtx, model->mBaseTransformMtx, sizeof(Mtx)) == 0 &&
                      memcmp(&mCalculatedBaseScale, &model->mBaseScale, sizeof(Vec)) == 0;
    if (same && mXanimePlayer == nullptr && mBvaPlayer == nullptr && model->mCalcCallBack == nullptr && model->mDeformData == nullptr &&
        model->mSkinDeform == nullptr && model->mVtxColorCalc == nullptr && model->mUnkCalc1 == nullptr && model->mUnkCalc2 == nullptr) {
        if (model->getModelData()->mCallBackNum == 0) {
            return true;
        }
    }
    if (!same) {
        memcpy(mCalculatedBaseMtx, model->mBaseTransformMtx, sizeof(Mtx));
        memcpy(&mCalculatedBaseScale, &model->mBaseScale, sizeof(Vec));
    }
    return false;
}

bool ModelManager::calcAnimSkipped() {
    if (!mCalculatedOnce) {
        return false;
    }
    if (mXanimePlayer != nullptr) {
        mXanimePlayer->_88 = false;
    }
    return true;
}
#endif

void ModelManager::calcView() {
    getJ3DModel()->viewCalc();
}

void ModelManager::entry() {
    getJ3DModel()->entry();
}

void ModelManager::newDifferedDLBuffer() {
    mDisplayListMaker->newDifferedDisplayList();
}

#ifdef __OLD3DS__
// The kinds of material animation (DisplayListMaker's flags) that give other values than at the
// last call: another animation or another frame. An animation whose keys are all equal gives the
// same ones at every frame (the castle garden's "Before", 26 materials, always playing).
u32 ModelManager::findMovingFlags() {
    const AnmPlayerBase* players[] = {mBpkPlayer, mBtkPlayer, mBtpPlayer, mBrkPlayer};
    static const u32 flags[] = {J3DDiffFlag_MatColor, 0x200, 0x20000, J3DDiffFlag_TevReg};
    u32 moving = 0;
    for (u32 i = 0; i < ARRAY_SIZE(players); i++) {
        if (players[i] == nullptr) {
            continue;
        }
        CalculatedAnm& last = mCalculatedAnm[i];
        J3DAnmBase* pAnmRes = players[i]->mAnmRes;
        if (pAnmRes != last.mAnmRes) {
            last.mAnmRes = pAnmRes;
            last.mIsConstant = players[i] == mBrkPlayer && pAnmRes != nullptr &&
                               rvlIsConstantBrk(static_cast< const J3DAnmTevRegKey* >(pAnmRes));
            moving |= flags[i];
        } else if (!last.mIsConstant && players[i]->mFrameCtrl.mFrame != last.mFrame) {
            moving |= flags[i];
        }
        last.mFrame = players[i]->mFrameCtrl.mFrame;
    }
    return moving;
}
#endif

// ##############################################################################################
// # The material animations write their values straight into the materials                      #
// #                                                                                            #
// # The game enters each animation into the materials' tables (J3DMaterialTable::entry...),    #
// # J3DMaterialAnm::calc walks the 24 places of every material for the entered ones, and the   #
// # tables are cleared again after the calculation. Here each animation goes once through its  #
// # own list of values, with the same checks, and leaves out the materials that stay still.    #
// ##############################################################################################
#ifdef __3DS__
static const bool* sStillMaterials;

static J3DMaterial* findAnimatedMaterial(J3DMaterialTable& table, u16 no) {
    if (sStillMaterials != nullptr && sStillMaterials[no]) {
        return nullptr;
    }
    J3DMaterial* material = table.getMaterialNodePointer(no);
    return material->getMaterialAnm() != nullptr ? material : nullptr;
}

static void writeMatColor(J3DMaterialTable& table, J3DAnmColor* pAnm) {
    const u16 num = pAnm->getUpdateMaterialNum();
    for (u16 i = 0; i < num; i++) {
        if (!pAnm->isValidUpdateMaterialID(i)) {
            continue;
        }
        if (J3DMaterial* material = findAnimatedMaterial(table, pAnm->getUpdateMaterialID(i))) {
            pAnm->getColor(i, material->getColorBlock()->getMatColor(0));
        }
    }
}

static void writeTexNo(J3DMaterialTable& table, J3DAnmTexPattern* pAnm) {
    const u16 num = pAnm->getUpdateMaterialNum();
    for (u16 i = 0; i < num; i++) {
        if (!pAnm->isValidUpdateMaterialID(i)) {
            continue;
        }
        if (J3DMaterial* material = findAnimatedMaterial(table, pAnm->getUpdateMaterialID(i))) {
            u16 texNo;
            pAnm->getTexNo(i, &texNo);
            material->getTevBlock()->setTexNo(pAnm->getAnmTable()[i].mTexNo, texNo);
        }
    }
}

static void writeTevReg(J3DMaterialTable& table, J3DAnmTevRegKey* pAnm) {
    const u16 cRegNum = pAnm->getCRegUpdateMaterialNum();
    for (u16 i = 0; i < cRegNum; i++) {
        if (!pAnm->isValidCRegUpdateMaterialID(i)) {
            continue;
        }
        const u8 color = pAnm->getAnmCRegKeyTable()[i].mColorId;
        J3DMaterial* material = findAnimatedMaterial(table, pAnm->getCRegUpdateMaterialID(i));
        if (material != nullptr && color < 3) {  // J3DMaterialAnm::calc leaves the fourth out
            pAnm->getTevColorReg(i, material->getTevBlock()->getTevColor(color));
        }
    }
    const u16 kRegNum = pAnm->getKRegUpdateMaterialNum();
    for (u16 i = 0; i < kRegNum; i++) {
        if (!pAnm->isValidKRegUpdateMaterialID(i)) {
            continue;
        }
        if (J3DMaterial* material = findAnimatedMaterial(table, pAnm->getKRegUpdateMaterialID(i))) {
            pAnm->getTevKonstReg(i, material->getTevBlock()->getTevKColor(pAnm->getAnmKRegKeyTable()[i].mColorId));
        }
    }
}

static void writeTexMtx(J3DMaterialTable& table, MaterialAnmPlayerBase* pPlayer) {
    J3DAnmTextureSRTKey* anm = static_cast< J3DAnmTextureSRTKey* >(pPlayer->mAnmRes);
    // As entryTexMtxAnimator: nothing in the calculation that makes a missing matrix.
    if (pPlayer->mWritableAnm != anm) {
        if (table.createTexMtxForAnimator(anm) != 0) {
            return;
        }
        pPlayer->mWritableAnm = anm;
    }
    const u16 num = anm->getUpdateMaterialNum();
    for (u16 i = 0; i < num; i++) {
        if (!anm->isValidUpdateMaterialID(i)) {
            continue;
        }
        const u8 matrix = anm->getUpdateTexMtxID(i);
        J3DMaterial* material = findAnimatedMaterial(table, anm->getUpdateMaterialID(i));
        if (material == nullptr || matrix == 0xff) {
            continue;
        }
        if (J3DTexCoord* coord = material->getTexCoord(matrix)) {
            coord->setTexGenMtx(matrix * 3 + 30);
        }
        J3DTexMtxInfo& info = material->getTexMtx(matrix)->getTexMtxInfo();
        info.mInfo = (info.mInfo & 0x3f) | (anm->getTexMtxCalcType() << 7);
        info.mCenter = *anm->getSRTCenter(i);
        anm->getTransform(i, &info.mSRT);
    }
}

void ModelManager::writeMaterialAnms(const bool* pStillMaterials) {
    sStillMaterials = pStillMaterials;
    MaterialAnmPlayerBase* players[] = {mBpkPlayer, mBtpPlayer, mBrkPlayer, mBtkPlayer};
    for (u32 i = 0; i < ARRAY_SIZE(players); i++) {
        if (players[i] == nullptr || players[i]->mAnmRes == nullptr) {
            continue;
        }
        players[i]->reflectFrame();
        J3DMaterialTable& table = players[i]->mModelData->mMaterialTable;
        if (table.isLocked()) {
            continue;
        }
        switch (i) {
        case 0:
            writeMatColor(table, static_cast< J3DAnmColor* >(players[i]->mAnmRes));
            break;
        case 1:
            writeTexNo(table, static_cast< J3DAnmTexPattern* >(players[i]->mAnmRes));
            break;
        case 2:
            writeTevReg(table, static_cast< J3DAnmTevRegKey* >(players[i]->mAnmRes));
            break;
        default:
            writeTexMtx(table, players[i]);
            break;
        }
    }
}
#endif

void ModelManager::updateDL(bool isDiffDL) {
#ifdef __3DS__
    // Material values are for drawing only (LiveActor::calcAnmMtx).
    if (gRvl3DSSkipJointCalc) {
        return;
    }
#endif
    OSLockMutex(&MR::MutexHolder< 0 >::sMutex);

    bool isUpdateDL = mDisplayListMaker != nullptr && mDisplayListMaker->isValidDiff();

    if (isUpdateDL) {
        mDisplayListMaker->update();

#ifndef __3DS__  // 3DS: writeMaterialAnms below
        if (mBtkPlayer != nullptr) {
            mBtkPlayer->beginDiff();
        }

        if (mBrkPlayer != nullptr) {
            mBrkPlayer->beginDiff();
        }

        if (mBtpPlayer != nullptr) {
            mBtpPlayer->beginDiff();
        }

        if (mBpkPlayer != nullptr) {
            mBpkPlayer->beginDiff();
        }
#endif
    }

#ifdef __3DS__
    const bool* stillMaterials = nullptr;
#ifdef __OLD3DS__
    if (isUpdateDL && isDiffDL && hostLowMemory()) {
        stillMaterials = mDisplayListMaker->findStillMaterials(findMovingFlags());
        gRvl3DSStillMaterials = stillMaterials;
    }
#endif
    if (isUpdateDL) {
        writeMaterialAnms(stillMaterials);
    }
    gRvl3DSMaterialAnmsWritten = true;
#endif
    getJ3DModel()->calcMaterial();
#ifdef __3DS__
    gRvl3DSMaterialAnmsWritten = false;
#endif

    if (isUpdateDL) {
        if (isDiffDL) {
            mDisplayListMaker->diff();
        }
#ifdef __OLD3DS__
        gRvl3DSStillMaterials = nullptr;
#endif

#ifndef __3DS__
        if (mBtkPlayer != nullptr) {
            mBtkPlayer->endDiff();
        }

        if (mBrkPlayer != nullptr) {
            mBrkPlayer->endDiff();
        }

        if (mBtpPlayer != nullptr) {
            mBtpPlayer->endDiff();
        }

        if (mBpkPlayer != nullptr) {
            mBpkPlayer->endDiff();
        }
#endif
    }

    OSUnlockMutex(&MR::MutexHolder< 0 >::sMutex);
}

void ModelManager::startBck(const char* pBckName, const char* pActorAnimName) {
    mXanimePlayer->changeAnimationBck(pBckName);
    mXanimePlayer->changeInterpoleFrame(0);
    changeBckSetting(pBckName, pActorAnimName, nullptr);
}

void ModelManager::startBckWithInterpole(const char* pBckName, s32 interpole) {
    mXanimePlayer->changeAnimationBck(pBckName);
    mXanimePlayer->changeInterpoleFrame(0);
    mXanimePlayer->changeInterpoleFrame(interpole);
}

void ModelManager::startBtk(const char* pBtkName) {
    stopBtk();
    mBtkPlayer->start(pBtkName);
    mDisplayListMaker->onCurFlagBtk(mBtkPlayer->mAnmRes);
}

void ModelManager::startBrk(const char* pBrkName) {
    stopBrk();
    mBrkPlayer->start(pBrkName);
    mDisplayListMaker->onCurFlagBrk(mBrkPlayer->mAnmRes);
}

void ModelManager::startBtp(const char* pBtpName) {
    stopBtp();
    mBtpPlayer->start(pBtpName);
    mDisplayListMaker->onCurFlagBtp(mBtpPlayer->mAnmRes);
}

void ModelManager::startBpk(const char* pBpkName) {
    stopBpk();
    mBpkPlayer->start(pBpkName);
    mDisplayListMaker->onCurFlagBpk(mBpkPlayer->mAnmRes);
}

void ModelManager::startBva(const char* pBvaName) {
    stopBva();
    mBvaPlayer->start(pBvaName);
}

void ModelManager::stopBtk() {
    if (mBtkPlayer->mAnmRes != nullptr) {
        mDisplayListMaker->offCurFlagBtk(mBtkPlayer->mAnmRes);
        mBtkPlayer->stop();
    }
}

void ModelManager::stopBrk() {
    if (mBrkPlayer->mAnmRes != nullptr) {
        mDisplayListMaker->offCurFlagBrk(mBrkPlayer->mAnmRes);
        mBrkPlayer->stop();
    }
}

void ModelManager::stopBtp() {
    if (mBtpPlayer->mAnmRes != nullptr) {
        mDisplayListMaker->offCurFlagBtp(mBtpPlayer->mAnmRes);
        mBtpPlayer->stop();
    }
}

void ModelManager::stopBpk() {
    if (mBpkPlayer->mAnmRes != nullptr) {
        mDisplayListMaker->offCurFlagBpk(mBpkPlayer->mAnmRes);
        mBpkPlayer->stop();
    }
}

void ModelManager::stopBva() {
    if (mBvaPlayer->mAnmRes != nullptr) {
        mBvaPlayer->stop();
    }
}

J3DFrameCtrl* ModelManager::getBckCtrl() const {
    return mXanimePlayer->_20;
}

J3DFrameCtrl* ModelManager::getBtkCtrl() const {
    return &mBtkPlayer->mFrameCtrl;
}

J3DFrameCtrl* ModelManager::getBrkCtrl() const {
    return &mBrkPlayer->mFrameCtrl;
}

J3DFrameCtrl* ModelManager::getBtpCtrl() const {
    return &mBtpPlayer->mFrameCtrl;
}

J3DFrameCtrl* ModelManager::getBpkCtrl() const {
    return &mBpkPlayer->mFrameCtrl;
}

J3DFrameCtrl* ModelManager::getBvaCtrl() const {
    return &mBvaPlayer->mFrameCtrl;
}

bool ModelManager::isBckStopped() const {
    return mXanimePlayer->_24[mXanimePlayer->_54].checkState(1);
}

bool ModelManager::isBtkStopped() const {
    if (mBtkPlayer != nullptr) {
        return mBtkPlayer->isStop();
    }

    return false;
}

bool ModelManager::isBrkStopped() const {
    if (mBrkPlayer != nullptr) {
        return mBrkPlayer->isStop();
    }

    return false;
}

bool ModelManager::isBtpStopped() const {
    if (mBtpPlayer != nullptr) {
        return mBtpPlayer->isStop();
    }

    return false;
}

bool ModelManager::isBpkStopped() const {
    if (mBpkPlayer != nullptr) {
        return mBpkPlayer->isStop();
    }

    return false;
}

bool ModelManager::isBvaStopped() const {
    if (mBvaPlayer != nullptr) {
        return mBvaPlayer->isStop();
    }

    return false;
}

bool ModelManager::isBtkPlaying(const char* pBtkName) const {
    return mBtkPlayer->isPlaying(pBtkName);
}

bool ModelManager::isBrkPlaying(const char* pBrkName) const {
    return mBrkPlayer->isPlaying(pBrkName);
}

bool ModelManager::isBpkPlaying(const char* pBpkName) const {
    return mBpkPlayer->isPlaying(pBpkName);
}

bool ModelManager::isBtpPlaying(const char* pBtpName) const {
    return mBtpPlayer->isPlaying(pBtpName);
}

bool ModelManager::isBvaPlaying(const char* pBvaName) const {
    return mBvaPlayer->isPlaying(pBvaName);
}

void ModelManager::initJointTransform() {
    mXanimePlayer->mCore->enableJointTransform(getJ3DModelData());
}

XjointTransform* ModelManager::getJointTransform(const char* pJointName) {
    s32 index = getJ3DModel()->getModelData()->getJointName()->getIndex(pJointName);
    return mXanimePlayer->mCore->getJointTransform(index);
}

ResourceHolder* ModelManager::getResourceHolder() const {
    if (mXanimeResourceTable == nullptr) {
        return mModelResourceHolder;
    }

    return mXanimeResourceTable->mResourceHolder;
}

ResourceHolder* ModelManager::getModelResourceHolder() const {
    return mModelResourceHolder;
}

J3DModel* ModelManager::getJ3DModel() const {
    if (mXanimePlayer == nullptr) {
        return mModel;
    }

    return mXanimePlayer->mModel;
}

J3DModelData* ModelManager::getJ3DModelData() const {
    return getJ3DModel()->mModelData;
}

const char* ModelManager::getPlayingBckName() const {
    if (mXanimePlayer != nullptr) {
        return mXanimePlayer->getCurrentBckName();
    }

    return nullptr;
}

void ModelManager::initModelAndAnimation(ResourceHolder* pModelHolder, const char* pModelName, ResourceHolder* pAnimationHolder, J3DMdlFlag flags) {
    mModelResourceHolder = pModelHolder;
    if (pAnimationHolder->mMotionResTable->mCount == 0) {
        mModel = MR::newJ3DModel(pModelHolder, pModelName, flags);
    } else {
        mXanimeResourceTable = MR::newXanimeResourceTable(pAnimationHolder);
        mXanimePlayer = MR::newXanimePlayer(pModelHolder, pModelName, pAnimationHolder, flags, mXanimeResourceTable);
    }
}

void ModelManager::initMaterialAnm() {
    ResourceHolder* pResourceHolder = getResourceHolder();
    J3DModelData* pModelData = getJ3DModelData();

    if (pResourceHolder->mMaterialBuf == nullptr) {
        pResourceHolder->newMaterialAnmBuffer(pModelData);
    }

    if (pResourceHolder->mBtkResTable->mCount != 0) {
        mBtkPlayer = new BtkPlayer(pResourceHolder, pModelData);
    }

    if (pResourceHolder->mBrkResTable->mCount != 0) {
        mBrkPlayer = new BrkPlayer(pResourceHolder, pModelData);
    }

    if (pResourceHolder->mBtpResTable->mCount != 0) {
        mBtpPlayer = new BtpPlayer(pResourceHolder, pModelData);
    }

    if (pResourceHolder->mBpkResTable->mCount != 0) {
        mBpkPlayer = new BpkPlayer(pResourceHolder, pModelData);
    }
}

void ModelManager::initVisibilityAnm() {
    ResourceHolder* pResourceHolder = getResourceHolder();

    if (pResourceHolder->mBvaResTable->mCount != 0) {
        mBvaPlayer = new BvaPlayer(pResourceHolder->getBvaResTable(), getJ3DModel());
    }
}

void ModelManager::calc() {
    if (mXanimePlayer != nullptr) {
        mXanimePlayer->calcAnm(0);
    }

    if (mBvaPlayer != nullptr) {
        mBvaPlayer->calc();
    }

    OSLockMutex(&MR::MutexHolder< 0 >::sMutex);
    getJ3DModel()->calc();
    OSUnlockMutex(&MR::MutexHolder< 0 >::sMutex);

    if (mXanimePlayer != nullptr) {
        mXanimePlayer->clearAnm(0);
    }
}

void ModelManager::changeBckSetting(const char* pBckName, const char* pActorAnimName, XanimePlayer* pXanimePlayer) {
    if (pXanimePlayer == nullptr) {
        pXanimePlayer = mXanimePlayer;
    }

    BckCtrl* pBckCtrl = getResourceHolder()->mBckCtrl;

    if (pBckCtrl != nullptr) {
        if (pActorAnimName == nullptr) {
            pActorAnimName = pBckName;
        }

        pBckCtrl->changeBckSetting(pActorAnimName, pXanimePlayer);
    }
}

void ModelManager::init(const char* pModelName, const char* pAnimationName, bool deferDisplayList) {
    char modelArchive[64];
    snprintf(modelArchive, sizeof(modelArchive), "%s.arc", pModelName);
    ResourceHolder* modelHolder = MR::createAndAddResourceHolder(modelArchive);
    ResourceHolder* animationHolder;
    if (pAnimationName == nullptr) {
        animationHolder = modelHolder;
    } else {
        char animationArchive[64];
        snprintf(animationArchive, sizeof(animationArchive), "%s.arc", pAnimationName);
        animationHolder = MR::createAndAddResourceHolder(animationArchive);
    }

    bool hasMaterialAnm = animationHolder->isExistMaterialAnm();
    bool hasDiffMaterial = DisplayListMaker::isExistDiffMaterial(static_cast< J3DModelData* >(modelHolder->mModelResTable->getRes(pModelName)));
    J3DMdlFlag flags = J3DMdlFlag_UseSharedDL;
    if (deferDisplayList || hasMaterialAnm || hasDiffMaterial) {
        flags = static_cast< J3DMdlFlag >(flags | J3DMdlFlag_DifferedDLBuffer);
    }

    initModelAndAnimation(modelHolder, pModelName, animationHolder, flags);
    initVisibilityAnm();
    if (hasMaterialAnm) {
        initMaterialAnm();
    }

    if (flags & J3DMdlFlag_DifferedDLBuffer) {
        mDisplayListMaker = new DisplayListMaker(getJ3DModel(), getResourceHolder());
        if (!deferDisplayList) {
            mDisplayListMaker->newDifferedDisplayList();
        }
    }
}
