#include "Game/LiveActor/LodCtrl.hpp"
#include "Game/LiveActor/ActorLightCtrl.hpp"
#include "Game/LiveActor/ClippingDirector.hpp"
#include "Game/LiveActor/ModelObj.hpp"
#include "Game/Util/ActorMovementUtil.hpp"
#include "Game/Util/ActorShadowUtil.hpp"
#include "Game/Util/CameraUtil.hpp"
#include "Game/Util/FileUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/ModelUtil.hpp"
#include <cstdio>
#ifdef __3DS__
#include "Game/Util/MathUtil.hpp"
#include "host.h"

// Instances showing their high, middle and low model, and hidden, counted per loop (LodCtrl::update).
u32 gRvl3DSLodShown[4];
#endif

namespace {
    const f32 sDefaultDistanceToMiddle = 2000.0f;
    const f32 sDefaultDistanceToLow = 3000.0f;

};  // namespace

extern const bool def;

LodCtrl::LodCtrl(LiveActor* pActor, const JMapInfoIter& rIter) {
    _0 = ::sDefaultDistanceToMiddle;
    _4 = ::sDefaultDistanceToLow;
    _8 = pActor;
    mActor = pActor;
    _10 = nullptr;
    _14 = nullptr;
    _18 = 0;
    _19 = 0;
    _1A = 1;
    _1B = 0;
    mViewGroupID = -1;
    mActorLightCtrl = nullptr;
    _1C = &def;
    _20 = &def;
    _24 = &def;
    _28 = &def;
    MR::getClippingDirector()->entryLodCtrl(this, rIter);
    mActorLightCtrl = mActor->mActorLightCtrl;
#ifdef __OLD3DS__
    mTurn3DS = reinterpret_cast< uintptr_t >(this) / sizeof(LodCtrl);
    mViews3DS = 0xFF;
#endif
}

void LodCtrl::offSyncShadowHost() {
    MR::offShadowVisibleSyncHostAll(mActor);
    _1A = 0;
}

void LodCtrl::appear() {
    MR::showModel(mActor);
    mActorLightCtrl = mActor->mActorLightCtrl;

    if (_10) {
        if (!MR::isDead(_10)) {
            _10->makeActorDead();
        }
    }

    if (_14) {
        if (!MR::isDead(_14)) {
            _14->makeActorDead();
        }
    }

    if (!_1A) {
        MR::offShadowVisibleSyncHostAll(mActor);
    }
}

void LodCtrl::kill() {
    MR::showModel(mActor);

    if (_10) {
        if (!MR::isDead(_10)) {
            _10->makeActorDead();
        }
    }

    if (_14) {
        if (!MR::isDead(_14)) {
            _14->makeActorDead();
        }
    }

    if (!_1A) {
        MR::onShadowVisibleSyncHostAll(mActor);
    }

    mActorLightCtrl = 0;
}

void LodCtrl::validate() {
    appear();
#ifdef __OLD3DS__
    mViews3DS = 0xFF;
#endif
    _18 = 1;
}

void LodCtrl::invalidate() {
    kill();
    _18 = 0;
}

#ifdef __OLD3DS__
// True 1 loop in 4, and at once when a view group or a demo asks for another model.
bool LodCtrl::isChosen3DS() {
    const u8 views = *_1C | *_20 << 1 | *_24 << 2 | *_28 << 3;
    if (hostLowMemory() && ++mTurn3DS % 4 != 0 && views == mViews3DS) {
        return false;
    }
    mViews3DS = views;
    return true;
}
#endif

void LodCtrl::update() {
    if (!MR::isDead(mActor) && _18) {
#ifdef __OLD3DS__
        if (!isChosen3DS()) {
            if (_8 != nullptr && _8 != mActor) {
                MR::copyTransRotateScale(mActor, _8);
            }
            return;
        }
        const LiveActor* const shown = _8;
#endif
        bool hasLod = _10 || _14;
        if (!hasLod) {
            if (*_28) {
                hideAllModel();
            } else {
                showHighModel();
            }

            return;
        }

        f32 distance = calcDistanceToCamera();
        f32 lowDistance = _4;
        f32 middleDistance = _0;
        if (*_28) {
            hideAllModel();
        } else if (*_1C) {
            showHighModel();
        } else if (_10 && *_20) {
            showMiddleModel();
        } else if (_14 && *_24) {
            showLowModel();
        } else if (distance < middleDistance) {
            showHighModel();
        } else if (!_10 && distance < lowDistance) {
            showHighModel();
        } else if (_10 && distance < lowDistance) {
            showMiddleModel();
        } else if (_14) {
            showLowModel();
        }

        if (_8 && _8 != mActor) {
            MR::copyTransRotateScale(mActor, _8);
        }
#ifdef __OLD3DS__
        // The model that goes away is hidden by the next choice: at the next loop.
        if (_8 != shown) {
            mViews3DS = 0xFF;
        }
#endif
#ifdef __3DS__
        // The model each instance shows, per loop, for the periodic log (native.cpp).
        gRvl3DSLodShown[*_28 ? 3 : _14 != nullptr && _8 == _14 ? 2 : _10 != nullptr && _8 == _10 ? 1 : 0]++;
#endif
    }
}

bool LodCtrl::isShowLowModel() const {
    return _14 != nullptr && _14 == _8;
}

void LodCtrl::setDistanceToMiddle(f32 dist) {
    _0 = dist;
}

f32 LodCtrl::calcDistanceToCamera() const {
    if (_1B) {
        return MR::calcCameraDistanceZ(mActor->mPosition);
    }

    return MR::calcDistanceToPlayer(mActor);
}

void LodCtrl::setDistanceToLow(f32 dist) {
    _4 = dist;
}

void LodCtrl::setDistanceToMiddleAndLow(f32 mid_dist, f32 low_dist) {
    _0 = mid_dist;
    _4 = low_dist;
}

namespace {
    void LodFuntionCall(LodCtrl* pCtrl, void (*pFunc)(LiveActor*)) NO_INLINE {
        pFunc(pCtrl->mActor);

        if (pCtrl->_10) {
            pFunc(pCtrl->_10);
        }

        if (pCtrl->_14) {
            pFunc(pCtrl->_14);
        }
    }

    template < typename T >
    void LodFuntionCall(LodCtrl* pCtrl, void (*pFunc)(LiveActor*, T), T arg) NO_INLINE {
        pFunc(pCtrl->mActor, arg);

        if (pCtrl->_10) {
            pFunc(pCtrl->_10, arg);
        }

        if (pCtrl->_14) {
            pFunc(pCtrl->_14, arg);
        }
    }

    template void LodFuntionCall< f32 >(LodCtrl*, void (*)(LiveActor*, f32), f32);
};  // namespace

void LodCtrl::setClippingTypeSphereContainsModelBoundingBox(f32 bounds) {
    ::LodFuntionCall< f32 >(this, MR::setClippingTypeSphereContainsModelBoundingBox, bounds);
}

void LodCtrl::setFarClipping(f32 clip) {
    ::LodFuntionCall< f32 >(this, MR::setClippingFar, clip);
}

void LodCtrl::invalidateClipping() {
    ::LodFuntionCall(this, MR::invalidateClipping);
}

void LodCtrl::showHighModel() {
    if (MR::isHiddenModel(mActor)) {
        if (mActorLightCtrl) {
            mActor->mActorLightCtrl->copy(mActorLightCtrl);
        }

        mActorLightCtrl = mActor->mActorLightCtrl;
        MR::showModel(mActor);
    } else {
        if (_10) {
            if (!MR::isDead(_10)) {
                _10->makeActorDead();
            }
        }

        if (_14) {
            if (!MR::isDead(_14)) {
                _14->makeActorDead();
            }
        }
    }

    _8 = mActor;
}

void LodCtrl::showMiddleModel() {
    if (MR::isDead(_10)) {
        if (mActorLightCtrl) {
            _10->mActorLightCtrl->copy(mActorLightCtrl);
        }

        mActorLightCtrl = _10->mActorLightCtrl;
        _10->makeActorAppeared();
        MR::calcAnimDirect(mActor);
    } else {
        if (!MR::isHiddenModel(mActor)) {
            MR::hideModelAndOnCalcAnim(mActor);
        }

        if (_14) {
            if (!MR::isDead(_14)) {
                _14->makeActorDead();
            }
        }
    }

    _8 = _10;
}

void LodCtrl::showLowModel() {
    if (MR::isDead(_14)) {
        if (mActorLightCtrl) {
            _14->mActorLightCtrl->copy(mActorLightCtrl);
        }

        mActorLightCtrl = _14->mActorLightCtrl;
        _14->makeActorAppeared();
        MR::calcAnimDirect(mActor);
    } else {
        if (!MR::isHiddenModel(mActor)) {
            MR::hideModelAndOnCalcAnim(mActor);
        }

        if (_10 && !MR::isDead(_10)) {
            _10->makeActorDead();
        }
    }

    _8 = _14;
}

void LodCtrl::hideAllModel() {
    if (!MR::isHiddenModel(mActor)) {
        MR::hideModelAndOnCalcAnim(mActor);
    }

    if (_10) {
        if (!MR::isDead(_10)) {
            _10->makeActorDead();
        }
    }

    if (_14) {
        if (!MR::isDead(_14)) {
            _14->makeActorDead();
        }
    }

    _8 = 0;
}

void LodCtrl::setViewCtrlPtr(const bool* pHigh, const bool* pMiddle, const bool* pLow, const bool* pHidden) {
    _1C = pHigh;
    _20 = pMiddle;
    _24 = pLow;
    _28 = pHidden;
}

void LodCtrl::createLodModel(int drawBufferType, int movementType, int calcAnimType) {
    _10 = initLodModel(drawBufferType, movementType, calcAnimType, false);
    _14 = initLodModel(drawBufferType, movementType, calcAnimType, true);

    if (_10 || _14) {
        appear();
        _18 = 1;
    } else {
        kill();
        _18 = 0;
    }
}

void LodCtrl::syncMaterialAnimation() {
    if (_10) {
        MR::syncMaterialAnimation(_10, mActor);
    }

    if (_14) {
        MR::syncMaterialAnimation(_14, mActor);
    }
}

void LodCtrl::syncJointAnimation() {
    if (_10) {
        MR::syncJointAnimation(_10, mActor);
    }

    if (_14) {
        MR::syncJointAnimation(_14, mActor);
    }
}

void LodCtrl::initLightCtrl() {
    if (_10) {
        MR::initLightCtrl(_10);
    }

    if (_14) {
        MR::initLightCtrl(_14);
    }
}

ModelObj* LodCtrl::initLodModel(int drawBufferType, int movementType, int calcAnimType, bool isLowModel) const {
    const char* res = MR::getModelResName(mActor);
    const char* type = isLowModel ? "Low" : "Middle";
    char buf[0x100];
    snprintf(buf, sizeof(buf), "/ObjectData/%s%s.arc", res, type);

    if (!MR::isFileExist(buf, false)) {
        return nullptr;
    }

    const char* objName = isLowModel ? MR::createLowModelObjName(mActor) : MR::createMiddleModelObjName(mActor);
    snprintf(buf, sizeof(buf), "%s%s", res, type);
    ModelObj* obj = new ModelObj(objName, buf, mActor->getBaseMtx(), drawBufferType, movementType, calcAnimType, false);
    obj->initWithoutIter();
    obj->makeActorDead();
    MR::setClippingTypeSphereContainsModelBoundingBox(obj, 100.0f);
    MR::copyTransRotateScale(mActor, obj);
    return obj;
}

bool LodCtrlFunction::isExistLodLowModel(const char* pName) {
    char buf[0x100];
    snprintf(buf, sizeof(buf), "/ObjectData/%sLow.arc", pName);
    return MR::isFileExist(buf, false);
}

const char* LodCtrl_FORCE_MATCH_STRING() {
    return "/ObjectData/%sMiddle.arc";
}

const bool def = false;
