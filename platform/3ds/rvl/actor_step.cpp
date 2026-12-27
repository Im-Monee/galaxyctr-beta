// ##############################################################################################
// # Plants at rest                                                                             #
// #                                                                                            #
// # Every flower and tuft of grass (PlantGroup.cpp) is an actor with a whole step of its own,  #
// # 70 at the Star Festival: animation, sounds, state, place. Until somebody touches it, that  #
// # step changes nothing once its still pose has begun, but it waits 20 times for the memory.  #
// # Such a plant is found out once, and then left alone until its state changes: 2 waits.      #
// # The linker puts the function below in the place of LiveActor::movement                     #
// # (tools/3ds/configure.py, "rule link"). Test: the hashes of tools/3ds/tests/world.          #
// # Its model is calculated once more in the first drawn loop of its rest and then keeps its   #
// # joints and materials, as nothing they come from can change (LiveActor::calcAnim).          #
// ##############################################################################################
#include "Game/Animation/BpkPlayer.hpp"
#include "Game/Animation/BrkPlayer.hpp"
#include "Game/Animation/BtkPlayer.hpp"
#include "Game/Animation/BtpPlayer.hpp"
#include "Game/Animation/BvaPlayer.hpp"
#include "Game/Animation/XanimePlayer.hpp"
#include "Game/AudioLib/AudAnmSoundObject.hpp"
#include "Game/LiveActor/ClippingActorInfo.hpp"
#include "Game/LiveActor/LiveActor.hpp"
#include "Game/LiveActor/ModelManager.hpp"
#include "Game/LiveActor/Spine.hpp"
#include "Game/NPC/TurnJointCtrl.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "host.h"

extern bool gRvl3DSSkipJointCalc;  // LiveActor.cpp: this loop is not drawn

extern "C" {

extern const char _ZN14NrvPlantMember15HostTypeNrvWait9sInstanceE[];  // its state, by itself
void __real__ZN9LiveActor8movementEv(LiveActor*);

// The step count of a plant's state from when it rests. No state lasts that long.
static const s32 RESTS = 0x40000000;

static bool isWaiting(const Spine* spine) {
    const void* const waits = _ZN14NrvPlantMember15HostTypeNrvWait9sInstanceE;
    return spine != nullptr && spine->mCurrNerve == waits && spine->mNextNerve == nullptr;
}

static bool plays(const AnmPlayerBase* player) {
    return player != nullptr && player->mAnmRes != nullptr;
}

// Whether the step just made would give the same at every loop.
static bool canRest(const LiveActor* plant) {
    if (!plant->mVelocity.isZero() || plant->mFlag.mIsCalcGravity || plant->mFlag.mIsDead ||
        plant->mSensorKeeper != nullptr || plant->mBinder != nullptr ||
        plant->mEffectKeeper != nullptr || plant->mCameraCtrl != nullptr ||
        plant->mShadowControllerList != nullptr) {
        return false;
    }
    const ModelManager* const model = plant->mModelManager;
    if (model != nullptr) {
        if (plays(model->mBtkPlayer) || plays(model->mBrkPlayer) || plays(model->mBtpPlayer) ||
            plays(model->mBpkPlayer) || plays(model->mBvaPlayer)) {
            return false;
        }
        // The animation of the skeleton has ended, blending included.
        const XanimePlayer* const player = model->mXanimePlayer;
        if (player != nullptr &&
            (!player->_7C || !(player->_20->mState & 1) || player->_20->_14 != 0 ||
             player->_08 != 1.0f || player->_68 != nullptr || player->_78 != 0 || player->_7D)) {
            return false;
        }
    }
    AudAnmSoundObject* const sounds = plant->mSoundObject;
    if (sounds != nullptr) {
        JAISoundHandles& handles = *sounds->getAnimatorHandles();
        for (int i = 0; i < handles.getNumHandles(); i++) {
            if (handles.getSound(i) != nullptr) {
                return false;
            }
        }
        return !sounds->hasAnim();
    }
    return true;
}

void __wrap__ZN9LiveActor8movementEv(LiveActor* self) {
    Spine* const spine = self->mSpine;
    const bool isPlant = isWaiting(spine);
    if (isPlant && spine->mStep >= RESTS) {
        if (self->mActorLightCtrl != nullptr) {
            MR::updateLightCtrl(self);  // a place's light can change, and is not in the model
        }
        return;
    }
    __real__ZN9LiveActor8movementEv(self);
    if (isPlant && isWaiting(spine) && canRest(self)) {
        spine->mStep = RESTS;
    }
}

void __real__ZN9LiveActor8calcAnimEv(LiveActor*);

void __wrap__ZN9LiveActor8calcAnimEv(LiveActor* self) {
    Spine* const spine = self->mSpine;
    const bool rests = isWaiting(spine) && spine->mStep >= RESTS;
    if (rests && spine->mStep > RESTS) {
        return;
    }
    __real__ZN9LiveActor8calcAnimEv(self);
    if (rests && !gRvl3DSSkipJointCalc) {
        spine->mStep = RESTS + 1;
    }
}

}  // extern "C"

// ##############################################################################################
// # The head that follows Mario                                                                #
// #                                                                                            #
// # Rosalina turns her head and chest to Mario (TurnJointCtrl) in a callback of her joints.    #
// # LiveActor::calcAnmMtx calculates a model with callbacks also in the loops that are not     #
// # drawn, for the bosses whose own code works in them. These only turn the pose that is seen: #
// # on an Old 3DS her 49 joints wait for a loop that is drawn.                                 #
// ##############################################################################################

extern "C" {

void __real__ZN13TurnJointCtrl19setCallBackFunctionEv(TurnJointCtrl*);

void __wrap__ZN13TurnJointCtrl19setCallBackFunctionEv(TurnJointCtrl* self) {
    if (!gRvl3DSSkipJointCalc || !hostLowMemory()) {
        __real__ZN13TurnJointCtrl19setCallBackFunctionEv(self);
    }
}

}  // extern "C"

// ##############################################################################################
// # What the camera sees                                                                       #
// #                                                                                            #
// # At every step each actor is tested against the camera, to rest while it is out of view:    #
// # 337 actors in Good Egg. One step in 2 to 4 is drawn, and the test is only needed there:    #
// # it is done in the step of the picture, before the picture. An actor wakes or rests up to   #
// # 3 steps later (a 20th of a second), always before it can be seen.                          #
// ##############################################################################################

extern "C" {

void __real__ZN17ClippingActorInfo13judgeClippingEv(ClippingActorInfo*);

void __wrap__ZN17ClippingActorInfo13judgeClippingEv(ClippingActorInfo* self) {
    if (hostGfxNextFrameDrawn()) {
        __real__ZN17ClippingActorInfo13judgeClippingEv(self);
    }
}

}  // extern "C"

// ##############################################################################################
// # Materials nobody sees                                                                      #
// #                                                                                            #
// # GameScene::calcAnim leaves out the materials' values in the loops that are not drawn. But  #
// # the objects with ground to walk on (platforms, planets, the Comet Observatory's own parts) #
// # are animated earlier, in the list of the movements, and there they were calculated at      #
// # every loop: at the Observatory 320 thousand cycles of 7800. So does EarthenPipe::control.  #
// # Their joints still move at every loop: Mario stands on them. A model's first calculation   #
// # stays whole. On an Old 3DS only.                                                           #
// ##############################################################################################
static bool isUnseen() {
    return hostLowMemory() && !hostGfxNextFrameDrawn();
}

extern "C" {

void __real__ZN12ModelManager8calcAnimEv(ModelManager*);
void __real__ZN2MR14updateMaterialEP9LiveActor(LiveActor*);

void __wrap__ZN12ModelManager8calcAnimEv(ModelManager* self) {
    const bool skipped = gRvl3DSSkipJointCalc;
    gRvl3DSSkipJointCalc = skipped || (self->mCalculatedOnce && isUnseen());
    __real__ZN12ModelManager8calcAnimEv(self);  // past calcAnmMtx the flag is for updateDL alone
    gRvl3DSSkipJointCalc = skipped;
}

void __wrap__ZN2MR14updateMaterialEP9LiveActor(LiveActor* actor) {
    if (!isUnseen()) {
        __real__ZN2MR14updateMaterialEP9LiveActor(actor);
    }
}

}  // extern "C"
