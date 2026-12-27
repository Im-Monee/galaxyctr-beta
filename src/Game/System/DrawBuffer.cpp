#include "Game/System/DrawBuffer.hpp"
#include "Game/LiveActor/ActorLightCtrl.hpp"
#include "Game/System/ShapePacketUserData.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/ModelUtil.hpp"
#include <JSystem/J3DGraphAnimator/J3DModel.hpp>
#include <JSystem/J3DGraphBase/J3DMaterial.hpp>
#include <cstring>

#ifdef __3DS__
extern "C" int hostDebugJ3dSkip(void);
// 3DS port (block N): native drawing of J3D packets (platform/3ds/gx/native.cpp).
bool rvlNativeBegin(J3DMaterial* pMaterial, J3DShapePacket* pFirst, bool userData);
bool rvlNativePacket(J3DShapePacket* pPacket, const ActorLightInfo* pActorLight, bool materialAmbient);
const ActorLightInfo* rvlNativeLoadedLight();
// Far models (platform/3ds/gx/native.cpp): the state of the model's far draw, built before its
// packets are; an instance small on screen drawn as one draw at its first packet, true for each
// of its packets then.
void rvlNativeFarPrepare(J3DModel* pModel);
bool rvlNativeFarPacket(J3DShapePacket* pPacket, const ActorLightInfo* pActorLight);
// Early culling (platform/3ds/gx/native.cpp): whether a packet may be in view, and the log's count
// of the packets of materials left out whole.
bool rvlNativePacketInView(J3DShapePacket* pPacket);
// Equal packets drawn together (native.cpp rvlNativeBatchPacket).
bool rvlNativeBatchPacket(J3DShapePacket* pPacket, const ActorLightInfo* pLight, bool ambient);
void rvlNativeBatchFlush();
void rvlNativeCountEarlyCulled(u32 packets);
#endif

#ifdef __3DS__
// A packet of a plain J3DDrawBuffer (only ScenarioSelectScene has them): its models natively, as
// DrawBufferShapeDrawer::draw. There is no scene to load a light from: the lights of the scene
// before it, which the Wii's GX keeps, are gone with that scene here.
void rvl3DSDrawMatPacket(J3DMatPacket* pPacket) {
    J3DShapePacket* first = pPacket->getShapePacket();
    if (first == nullptr || first->mpShape == nullptr) {
        return;
    }
    if (!rvlNativeBegin(pPacket->mpMaterial, first, MR::getJ3DShapePacketUserData(first) != nullptr)) {
        return;
    }
    for (J3DShapePacket* packet = first; packet != nullptr; packet = static_cast< J3DShapePacket* >(packet->getNextPacket())) {
        if ((packet->mpShape->mFlags & 1) == 0) {
            rvlNativePacket(packet, nullptr, true);
        }
    }
}
#endif

DrawBufferShapeDrawer::DrawBufferShapeDrawer(J3DMaterial* pMaterial, J3DMatPacket* pMatPacket)
    : mMaterial(pMaterial), mMatPacket(pMatPacket), _8(1), mMaxPackets(0), mNumPackets(0), mPackets(nullptr) {
}

void DrawBufferShapeDrawer::init(s32 a1) {
    mMaxPackets = a1 * _8;
    mPackets = new PacketInfo*[mMaxPackets];

    for (s32 idx = 0; idx < mMaxPackets; idx++) {
        PacketInfo* packet = new PacketInfo();
        mPackets[idx] = packet;
        mPackets[idx]->mShapePacket = nullptr;
        mPackets[idx]->mLightLoader = nullptr;
        mPackets[idx]->mLightCtrl = nullptr;
    }
}

void DrawBufferShapeDrawer::swap(DrawBufferShapeDrawer* pOther) {
    J3DMaterial* material = mMaterial;
    J3DMatPacket* matPacket = mMatPacket;
    s32 __8 = _8;

    mMaterial = pOther->mMaterial;
    mMatPacket = pOther->mMatPacket;
    _8 = pOther->_8;

    pOther->mMaterial = material;
    pOther->mMatPacket = matPacket;
    pOther->_8 = __8;
}

void DrawBufferShapeDrawer::draw() const {
#ifdef __3DS__
    // 3DS port A/B timing (debug.txt j3dskip=1): the budget a native model renderer could win.
    if (hostDebugJ3dSkip()) {
        return;
    }
    // The 3DS target must never enter J3D/GX display-list code. Unsupported or absent
    // .n3d packets are recorded and skipped by the native renderer.
    if (mNumPackets <= 0) {
        return;
    }
    // A material none of whose packets is in view is not begun (rvlNativePacketInView: the late
    // culling's test, made before the material and the matrices are built). Its light loaders
    // still run: the next packets without one take the light loaded last.
    bool inView = false;
    for (s32 idx = 0; idx < mNumPackets && !inView; idx++) {
        J3DShapePacket* packet = mPackets[idx]->mShapePacket;
        inView = (packet->mpShape->mFlags & 1) == 0 && rvlNativePacketInView(packet);
    }
    if (!inView) {
        for (s32 idx = 0; idx < mNumPackets; idx++) {
            if (getLightLoader(idx) != nullptr) {
                getLightLoader(idx)->loadLight();
            }
        }
        rvlNativeCountEarlyCulled(mNumPackets);
        return;
    }
    J3DShapePacket* first = mPackets[0]->mShapePacket;
    if (!rvlNativeBegin(mMaterial, first, MR::getJ3DShapePacketUserData(first) != nullptr)) {
        return;
    }
    // The material's display list sets the ambient colour on the Wii, so the actor light's ambient
    // only counts once a loadLight runs after it (below). Lights loaded earlier keep their lights.
    bool materialAmbient = true;
    for (s32 idx = 0; idx < mNumPackets; idx++) {
        J3DShapePacket* packet = mPackets[idx]->mShapePacket;
        // As on the Wii, a packet without a light loader is lit by the light loaded last (the
        // group's, or the previous packet's): loadLight records it (LightFunction).
        if (getLightLoader(idx) != nullptr) {
            getLightLoader(idx)->loadLight();
            materialAmbient = false;
        }
        // Equal packets of a one-matrix shape (the festival's flowers) go out together on the
        // Old 3DS, up to 10 in a draw (native.cpp rvlNativeBatchPacket). Any other packet draws
        // the batch so far first.
        const ActorLightInfo* light = rvlNativeLoadedLight();
        const bool shown = (packet->mpShape->mFlags & 1) == 0;
        if (shown && !rvlNativeBatchPacket(packet, light, materialAmbient) &&
            !rvlNativeFarPacket(packet, light)) {
            rvlNativePacket(packet, light, materialAmbient);
        }
    }
    rvlNativeBatchFlush();
    return;
#endif
    mMatPacket->mpDisplayListObj->callDL();

    J3DShapePacket* firstPacket = mPackets[0]->mShapePacket;
    firstPacket->mpShape->loadPreDrawSetting();
    if (MR::getJ3DShapePacketUserData(firstPacket) != nullptr) {
        MR::getJ3DShapePacketUserData(firstPacket)->callDL();
    }

    for (s32 idx = 0; idx < mNumPackets; idx++) {
        J3DShapePacket* packet = mPackets[idx]->mShapePacket;

        if (getLightLoader(idx) != nullptr) {
            getLightLoader(idx)->loadLight();
        }

        if ((packet->mpShape->mFlags & 1) == 0) {
            if (packet->mpDisplayListObj != nullptr) {
                packet->mpDisplayListObj->callDL();
            }
            packet->drawFast();
        }
    }
}

void DrawBufferShapeDrawer::add(const J3DShapePacket* pShapePacket, const ActorLightCtrl* pLightCtrl) {
    bool setLightLoader = false;
    s32 index = findLightSortIndex(pLightCtrl, &setLightLoader);

    PacketInfo* packet = mPackets[mNumPackets];
    packet->mShapePacket = const_cast< J3DShapePacket* >(pShapePacket);
    packet->mLightCtrl = const_cast< ActorLightCtrl* >(pLightCtrl);

    if (setLightLoader) {
        packet->mLightLoader = const_cast< ActorLightCtrl* >(pLightCtrl);
    } else {
        packet->mLightLoader = nullptr;
    }

    for (s32 idx = mNumPackets - 1; idx >= index; idx--) {
        mPackets[idx + 1] = mPackets[idx];
    }

    mPackets[index] = packet;
    mNumPackets++;
}

void DrawBufferShapeDrawer::remove(const J3DShapePacket* pShapePacket) {
    PacketInfo* packet;
    for (s32 removeIdx = 0; removeIdx < mNumPackets; removeIdx++) {
        packet = mPackets[removeIdx];
        if (packet->mShapePacket == pShapePacket) {
            for (s32 idx = removeIdx; idx < mNumPackets - 1; idx++) {
                mPackets[idx] = mPackets[idx + 1];
            }
            if (packet->mLightLoader != nullptr && removeIdx < mNumPackets - 1) {
                mPackets[removeIdx]->mLightLoader = mPackets[removeIdx]->mLightCtrl;
            }
            mNumPackets--;
            mPackets[mNumPackets] = packet;
            return;
        }
    }
}

void DrawBufferShapeDrawer::resetLightSort(const ActorLightCtrl* pLightCtrl) {
    PacketInfo* packet;
    for (s32 idx = 0; idx < mNumPackets; idx++) {
        packet = mPackets[idx];
        if (packet->mLightCtrl == pLightCtrl) {
            J3DShapePacket* shapePacket = packet->mShapePacket;
            remove(shapePacket);
            add(shapePacket, pLightCtrl);
            return;
        }
    }
}

s32 DrawBufferShapeDrawer::findLightSortIndex(const ActorLightCtrl* pLightCtrl, bool* pSetLightLoader) const {
    *pSetLightLoader = false;

    if (pLightCtrl == nullptr) {
        return mNumPackets;
    }

    if (pLightCtrl->_1C != 0) {
        *pSetLightLoader = true;
        return mNumPackets;
    }

    bool foundLight = false;
    for (s32 idx = 0; idx < mNumPackets; idx++) {
        if (mPackets[idx]->mLightLoader != nullptr) {
            if (foundLight) {
                return idx;
            }

            if (pLightCtrl->isSameLight(mPackets[idx]->mLightLoader)) {
                foundLight = true;
            }
        }
    }

    if (!foundLight) {
        *pSetLightLoader = true;
    }
    return mNumPackets;
}

DrawBuffer::DrawBuffer(J3DModel* pModel)
    : mModelData(pModel->mModelData), mModel(pModel), _8(0), mNumActors(0), mNumMaterials(0), mMaterialNos(nullptr), mNumShapeDrawers(0),
      mNumOpaShapeDrawers(0), mShapeDrawers(nullptr) {
}

void DrawBuffer::init(int a1) {
    _8 = a1;
    initTable();
}

void DrawBuffer::add(const LiveActor* pActor) {
    J3DModel* model = MR::getJ3DModel(pActor);
    ActorLightCtrl* lightCtrl = MR::getLightCtrl(pActor);

    for (s32 idx = 0; idx < mNumMaterials; idx++) {
        getShapeDrawerByMatNo(idx)->add(model->getShapePacket(mModelData->mMaterialTable.getMaterialNodePointer(idx)->getShape()->mIndex), lightCtrl);
    }
    mNumActors++;
}

void DrawBuffer::remove(const LiveActor* pActor) {
    J3DModel* model = MR::getJ3DModel(pActor);

    for (s32 idx = 0; idx < mNumMaterials; idx++) {
        getShapeDrawerByMatNo(idx)->remove(model->getShapePacket(mModelData->mMaterialTable.getMaterialNodePointer(idx)->getShape()->mIndex));
    }
    mNumActors--;
}

void DrawBuffer::resetLightSort(const ActorLightCtrl* pLightCtrl) {
    J3DModel* model = MR::getJ3DModel(pLightCtrl->mActor);

    for (s32 idx = 0; idx < mNumMaterials; idx++) {
        getShapeDrawerByMatNo(idx)->resetLightSort(pLightCtrl);
    }
}

void DrawBuffer::drawOpa() const {
    if (mNumActors > 0) {
        // 3DS: the model decides whether it draws as its far model this frame (native.cpp).
#ifdef __3DS__
        rvlNativeFarPrepare(mModel);
#endif
        J3DShape::sOldVcdVatCmd = nullptr;
        for (s32 idx = 0; idx < mNumOpaShapeDrawers; idx++) {
            getShapeDrawerByIndex(idx)->draw();
        }
    }
}

void DrawBuffer::drawXlu() const {
    if (mNumActors > 0) {
        J3DShape::sOldVcdVatCmd = nullptr;
        for (s32 idx = mNumOpaShapeDrawers; idx < mNumShapeDrawers; idx++) {
            getShapeDrawerByIndex(idx)->draw();
        }
    }
}

namespace {
    s32 getSortedMaterialIndex(int materialIndex, J3DModel* pModel) {
        J3DMaterial* material;
        material = MR::getMaterial(pModel, materialIndex);
        for (s32 idx = 0; idx < materialIndex; idx++) {
            if (MR::getMaterial(pModel, idx)->getDiffFlag() == material->getDiffFlag()) {
                return idx;
            }
        }
        return -1;
    }
};  // namespace

void DrawBuffer::initTable() {
    mNumMaterials = MR::getMaterialNum(mModel);
    mNumShapeDrawers = mModelData->mMaterialTable.mUniqueMatNum;

    J3DModel* model = mModel;
    s32 idx, numOpaMaterials;
    numOpaMaterials = 0;
    for (idx = 0; idx < MR::getMaterialNum(model); idx++) {
        if (!MR::getMaterial(model, idx)->isDrawModeOpaTexEdge()) {
            if (::getSortedMaterialIndex(idx, model) < 0) {
                numOpaMaterials++;
            }
        }
    }
    mNumOpaShapeDrawers = numOpaMaterials;

    mMaterialNos = new s32[mNumMaterials];
    for (s32 idx = 0; idx < mNumMaterials; idx++) {
        mMaterialNos[idx] = -1;
    }

    mShapeDrawers = new DrawBufferShapeDrawer*[mNumShapeDrawers];

    for (s32 idx = 0; idx < mNumShapeDrawers; idx++) {
        mShapeDrawers[idx] = nullptr;
    }

    s32 opaIndex = 0;
    s32 xluIndex = 0;
    for (s32 idx = 0; idx < mNumMaterials; idx++) {
        J3DMaterial* material = MR::getMaterial(mModel, idx);
        s32 index = ::getSortedMaterialIndex(idx, mModel);

        if (index >= 0) {
            s32 matNo = mMaterialNos[index];
            mMaterialNos[idx] = matNo;
            mShapeDrawers[matNo]->_8++;
            continue;
        }

        if (!material->isDrawModeOpaTexEdge()) {
            mMaterialNos[idx] = opaIndex;
            mShapeDrawers[opaIndex] = new DrawBufferShapeDrawer(material, mModel->getMatPacket(idx));
            opaIndex++;
        } else {
            mMaterialNos[idx] = xluIndex + mNumOpaShapeDrawers;
            mShapeDrawers[xluIndex + mNumOpaShapeDrawers] = new DrawBufferShapeDrawer(material, mModel->getMatPacket(idx));
            xluIndex++;
        }
    }

    // sort Opa
    for (s32 idx = 0; idx < mNumOpaShapeDrawers - 1; idx++) {
        for (s32 idx2 = idx + 1; idx2 < mNumOpaShapeDrawers; idx2++) {
            sortShapeDrawer(idx, idx2);
        }
    }

    // sort Xlu
    for (s32 idx = mNumOpaShapeDrawers; idx < mNumShapeDrawers - 1; idx++) {
        for (s32 idx2 = idx + 1; idx2 < mNumShapeDrawers; idx2++) {
            sortShapeDrawer(idx, idx2);
        }
    }

    for (s32 idx = 0; idx < mNumShapeDrawers; idx++) {
        mShapeDrawers[idx]->init(_8);
    }
}

void DrawBuffer::sortShapeDrawer(s32 matNo1, s32 matNo2) {
    DrawBufferShapeDrawer* drawerA = getShapeDrawerByIndex(matNo1);
    DrawBufferShapeDrawer* drawerB = getShapeDrawerByIndex(matNo2);
    const char* nameA = MR::getMaterialName(mModelData, drawerA->mMaterial->mIndex);
    const char* nameB = MR::getMaterialName(mModelData, drawerB->mMaterial->mIndex);

    if (strcasecmp(nameA, nameB) > 0) {
        drawerA->swap(drawerB);

        for (s32 idx = 0; idx < mNumMaterials; idx++) {
            if (matNo1 == mMaterialNos[idx]) {
                mMaterialNos[idx] = matNo2;
            } else if (matNo2 == mMaterialNos[idx]) {
                mMaterialNos[idx] = matNo1;
            }
        }
    }
}
