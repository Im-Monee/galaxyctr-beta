#include "Game/LiveActor/DisplayListMaker.hpp"
#include "Game/Animation/MaterialAnmBuffer.hpp"
#include "Game/LiveActor/MaterialCtrl.hpp"
#include "Game/System/ResourceHolder.hpp"
#include "Game/Util.hpp"
#include <JSystem/J3DGraphAnimator/J3DAnimation.hpp>
#include <JSystem/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3DGraphBase/J3DMaterial.hpp>
#include <JSystem/J3DGraphBase/J3DSys.hpp>
#include <algorithm>

#ifdef __3DS__
// 3DS port (block N): keeps a model instance's material values (platform/3ds/gx/native.cpp).
void rvlNativeSnapshot(J3DModel* pModel, u16 material);
#endif

#ifdef __OLD3DS__
bool rvlNativeSnapshotKept(const J3DModel* pModel, u16 material);
extern const bool* gRvl3DSStillMaterials;  // J3DModel.cpp
#endif

void DisplayListMaker_FORCE_MATCH_INLINE(J3DTexture* pTexture, const ResTIMG& rTexture) {
    pTexture->setResTIMG(0, rTexture);
}

DisplayListMaker::DisplayListMaker(J3DModel* pModel, const ResourceHolder* pResHolder) : mModel(pModel), mFogCtrl(), mResHolder(pResHolder) {
    u16 materialNum = mModel->getModelData()->getMaterialNum();
    mPrgFlag = new u32[materialNum];
    mCurFlag = new u32[materialNum];
    MR::zeroMemory(mPrgFlag, materialNum * sizeof(u32));
    MR::zeroMemory(mCurFlag, materialNum * sizeof(u32));
    mMaterialCtrl.init(materialNum * 4);
#ifdef __OLD3DS__
    mMaterialsChecked = false;
    mAnimationStarted = true;
#endif
}

void DisplayListMaker::update() {
    std::for_each(mMaterialCtrl.begin(), mMaterialCtrl.end(), std::mem_fun(&MaterialCtrl::update));
}

void DisplayListMaker::diff() {
#ifdef __3DS__  // once for the whole model: each one lets the other threads in
    MR::ProhibitSchedulerAndInterrupts prohibit(false);
#endif
    for (u16 i = 0; i < mModel->getModelData()->getMaterialNum(); i++) {
#ifdef __OLD3DS__
        if (gRvl3DSStillMaterials != nullptr && gRvl3DSStillMaterials[i]) {
            continue;
        }
#endif
        if (mCurFlag[i]) {
#ifndef __3DS__
            MR::ProhibitSchedulerAndInterrupts prohibit(false);
#endif
            j3dSys.setMatPacket(mModel->getMatPacket(i));
            mModel->getModelData()->getMaterialNodePointer(i)->diff(getDiffFlag(i));
#ifdef __3DS__
            rvlNativeSnapshot(mModel, i);  // block N: this instance's material values for native drawing
#endif
        }
    }
}

#ifdef __OLD3DS__
// ##############################################################################################
// # Materials that would come out the same                                                     #
// #                                                                                            #
// # movingFlags are the kinds of animation that gave new values since this instance's last     #
// # calculation (ModelManager::findMovingFlags). A material changed only by the other kinds    #
// # keeps its snapshot, which holds exactly what the calculation would give. Not a material a  #
// # MaterialCtrl or the camera changes (mPrgFlag), and none when an animation has started: a   #
// # stopped one is calculated without a snapshot. Only for a model alone with its data (the    #
// # castle garden, not the Toads): copies share the materials, and a copy without one of the   #
// # animations draws with what the last calculated copy left there.                            #
// ##############################################################################################
const bool* DisplayListMaker::findStillMaterials(u32 movingFlags) {
    static bool sStill[256];
    const bool isStarted = mAnimationStarted;
    mAnimationStarted = false;
    // The kinds of animation: bpk, btk, btp and brk.
    const u32 animationFlags = J3DDiffFlag_MatColor | 0x200 | 0x20000 | J3DDiffFlag_TevReg;
    const J3DModelData* pData = mModel->getModelData();
    const u16 materialNum = pData->getMaterialNum();
    if (isStarted || !mMaterialsChecked || pData->mModelNum != 1 || materialNum > ARRAY_SIZE(sStill)) {
        return nullptr;
    }
    for (u16 i = 0; i < materialNum; i++) {
        const u32 flag = mCurFlag[i];
        sStill[i] = flag != 0 && mPrgFlag[i] == 0 && (flag & ~animationFlags) == 0 &&
                    (getDiffFlag(i) & movingFlags) == 0 &&
                    rvlNativeSnapshotKept(mModel, i);
    }
    return sStill;
}
#endif

void DisplayListMaker::newDifferedDisplayList() {
    checkMaterial();

    for (u16 i = 0; i < mModel->getModelData()->getMaterialNum(); i++) {
        u32 flag = getDiffFlag(i);
        if (flag) {
            mModel->getMatPacket(i)->getShapePacket()->newDifferedDisplayList(flag);
        }
    }
}

bool DisplayListMaker::isValidDiff() {
    return true;
}

void DisplayListMaker::onPrgFlag(u16 materialNo, u32 flag) {
    mPrgFlag[materialNo] |= flag;
}

void DisplayListMaker::onCurFlag(u16 materialNo, u32 flag) {
    mCurFlag[materialNo] |= flag;
}

u32 DisplayListMaker::getDiffFlag(s32 materialNo) const {
    u32 flag = mPrgFlag[materialNo];
    if (mResHolder->mMaterialBuf) {
        flag |= mResHolder->mMaterialBuf->getDiffFlag(materialNo);
    }

    return flag;
}

FogCtrl* DisplayListMaker::addFogCtrl(bool useAllMaterials) {
    FogCtrl* fog = new FogCtrl(mModel->mModelData, useAllMaterials);
    push(fog);
    mFogCtrl = fog;
    onBothFlagAll(0x10000000);
    return fog;
}

MatColorCtrl* DisplayListMaker::addMatColorCtrl(const char* pName, u32 color, const J3DGXColor* pColor) {
    MatColorCtrl* ctrl = new MatColorCtrl(mModel->mModelData, pName, color, pColor);
    push(ctrl);
    s16 materialNo = MR::getMaterialNo(mModel->mModelData, pName);
    onBothFlag(materialNo, 1);
    return ctrl;
}

TexMtxCtrl* DisplayListMaker::addTexMtxCtrl(const char* pName) {
    TexMtxCtrl* ctrl = new TexMtxCtrl(mModel->mModelData, pName);
    push(ctrl);
    s16 materialNo = MR::getMaterialNo(mModel->mModelData, pName);
    onBothFlag(materialNo, 0x200);
    return ctrl;
}

ProjmapEffectMtxSetter* DisplayListMaker::addProjmapEffectMtxSetter() {
    ProjmapEffectMtxSetter* setter = new ProjmapEffectMtxSetter(mModel, mResHolder);
    push(setter);
    return setter;
}

MirrorReflectionMtxSetter* DisplayListMaker::addMirrorReflectionMtxSetter() {
    MirrorReflectionMtxSetter* setter = new MirrorReflectionMtxSetter(mModel, mResHolder);
    push(setter);
    return setter;
}

void DisplayListMaker::offCurFlagBpk(const J3DAnmBase* pAnm) {
    MR::offDiffFlagBpk(mCurFlag, static_cast< const J3DAnmColorKey* >(pAnm), "");
}

void DisplayListMaker::onCurFlagBtp(const J3DAnmBase* pAnm) {
#ifdef __OLD3DS__
    mAnimationStarted = true;
#endif
    MR::onDiffFlagBtp(mCurFlag, static_cast< const J3DAnmTexPattern* >(pAnm), "");
}

void DisplayListMaker::offCurFlagBtp(const J3DAnmBase* pAnm) {
    MR::offDiffFlagBtp(mCurFlag, static_cast< const J3DAnmTexPattern* >(pAnm), "");
}

void DisplayListMaker::onCurFlagBtk(const J3DAnmBase* pAnm) {
#ifdef __OLD3DS__
    mAnimationStarted = true;
#endif
    MR::onDiffFlagBtk(mCurFlag, static_cast< const J3DAnmTextureSRTKey* >(pAnm), "");
}

void DisplayListMaker::offCurFlagBtk(const J3DAnmBase* pAnm) {
    MR::offDiffFlagBtk(mCurFlag, static_cast< const J3DAnmTextureSRTKey* >(pAnm), "");
}

void DisplayListMaker::onCurFlagBrk(const J3DAnmBase* pAnm) {
#ifdef __OLD3DS__
    mAnimationStarted = true;
#endif
    MR::onDiffFlagBrk(mCurFlag, static_cast< const J3DAnmTevRegKey* >(pAnm), "");
}

void DisplayListMaker::offCurFlagBrk(const J3DAnmBase* pAnm) {
    MR::offDiffFlagBrk(mCurFlag, static_cast< const J3DAnmTevRegKey* >(pAnm), "");
}

void DisplayListMaker::push(MaterialCtrl* pCtrl) {
    mMaterialCtrl.push_back(pCtrl);
}

void DisplayListMaker::onBothFlag(u16 materialNo, u32 flag) {
    onPrgFlag(materialNo, flag);
    onCurFlag(materialNo, flag);
}

void DisplayListMaker::onBothFlagAll(u32 flag) {
    for (u16 i = 0; i < mModel->getModelData()->getMaterialNum(); i++) {
        onBothFlag(i, flag);
    }
}

void DisplayListMaker::checkMaterial() {
#ifdef __OLD3DS__
    mMaterialsChecked = true;
#endif
    checkTexture();

    for (u16 i = 0; i < mModel->getModelData()->getMaterialNum(); i++) {
        if (!MR::isNormalTexMtx(mModel->getModelData()->getMaterialNodePointer(i))) {
            onBothFlag(i, 0x200);
        }
    }

    checkViewProjmapEffectMtx();
}

void DisplayListMaker::checkViewProjmapEffectMtx() {
    J3DMaterial* material;
    for (u16 i = 0; i < mModel->getModelData()->getMaterialNum(); i++) {
        material = mModel->getModelData()->getMaterialNodePointer(i);
        for (u32 j = 0; j < 8; j++) {
            J3DTexMtx* texMtx = material->getTexMtx(j);
            if (texMtx && (texMtx->getTexMtxInfo().mInfo & 0x3FU) == J3DTexMtxMode_ViewProjmap && MR::isUseTexMtx(material, j)) {
                addViewProjmapEffectMtxSetter();
                return;
            }
        }
    }
}

ViewProjmapEffectMtxSetter* DisplayListMaker::addViewProjmapEffectMtxSetter() {
    ViewProjmapEffectMtxSetter* setter = new ViewProjmapEffectMtxSetter(mModel->getModelData());
    push(setter);
    return setter;
}

MarioShadowProjmapMtxSetter* DisplayListMaker::addMarioShadowProjmapMtxSetter() {
    MarioShadowProjmapMtxSetter* setter = new MarioShadowProjmapMtxSetter(mModel, mResHolder);
    push(setter);
    return setter;
}

void DisplayListMaker::onCurFlagBpk(const J3DAnmBase* pAnm) {
#ifdef __OLD3DS__
    mAnimationStarted = true;
#endif
    MR::onDiffFlagBpk(mCurFlag, static_cast< const J3DAnmColorKey* >(pAnm), "");
}

void DisplayListMaker::checkTexture() {
    bool hasShadowSetter = false;
    for (u16 i = 0; i < mModel->getModelData()->getTexture()->getNum(); i++) {
        const char* name = mModel->getModelData()->getTextureName()->getName(i);
        if (MR::isEqualString(name, "IndDummy")) {
            for (u16 j = 0; j < mModel->getModelData()->getMaterialNum(); j++) {
                if (MR::isUseTex(mModel->getModelData()->getMaterialNodePointer(j), i)) {
                    onBothFlag(j, 0x4020000);
                }
            }

            mModel->getModelData()->getTexture()->setResTIMG(i, *MR::getScreenResTIMG());
        }

        if (MR::isEqualString(name, "ShadowProjDummy")) {
            for (u16 j = 0; j < mModel->getModelData()->getMaterialNum(); j++) {
                if (MR::isUseTex(mModel->getModelData()->getMaterialNodePointer(j), i)) {
                    onBothFlag(j, 0x4020000);
                }
            }

            const JUTTexture* texture = MR::getMarioShadowTex();
            mModel->getModelData()->getTexture()->setResTIMG(i, *texture->getTexInfo());

            if (!hasShadowSetter) {
                addMarioShadowProjmapMtxSetter();
                hasShadowSetter = true;
            }
        }
    }
}

bool DisplayListMaker::isExistDiffMaterial(const J3DModelData* pModelData) {
    if (pModelData->getTextureName()->getIndex("IndDummy") != -1) {
        return true;
    }

    if (pModelData->getTextureName()->getIndex("ShadowDummy") != -1) {
        return true;
    }

    for (u16 i = 0; i < pModelData->getMaterialNum(); i++) {
        if (!MR::isNormalTexMtx(pModelData->getMaterialNodePointer(i))) {
            return true;
        }
    }

    return false;
}
