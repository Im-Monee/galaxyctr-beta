#include "Game/AreaObj/AreaObjContainer.hpp"
#include "Game/AreaObj/AreaObj.hpp"
#include "Game/AreaObj/CubeCamera.hpp"
#include "Game/AreaObj/GlaringLightArea.hpp"
#include "Game/AreaObj/ImageEffectArea.hpp"
#include "Game/AreaObj/LightAreaHolder.hpp"
#include "Game/AreaObj/WarpCube.hpp"
#include "Game/AreaObj/WaterArea.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include <algorithm>
#include <cstring>

namespace {
    struct IsManagerName : std::binary_function< AreaObjMgr*, const char*, bool > {
        bool operator()(const AreaObjMgr* pManager, const char* pName) const {
            const char* pMatch = strstr(pName, pManager->mName);
            return pMatch != nullptr && pMatch == pName;
        }
    };

    template < typename T >
    AreaObjMgr* createManager(s32 numMax, const char* pName) {
        return new T(numMax, pName);
    }

    const Name2CreateManagerFunc cCreateTable[] = {
        {
            "SwitchArea",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "RaceJudgeCube",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "NinForceWindCube",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "NinAbyssCube",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "CubeCamera",
            0xA0,
            createManager< CubeCameraMgr >,
        },
        {
            "BindEndCube",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "EffectCylinder",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "DeathArea",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "WarpCube",
            0x40,
            createManager< WarpCubeMgr >,
        },
        {
            "TripodBossStepStart",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "Water",
            0x40,
            createManager< WaterAreaMgr >,
        },
        {
            "PlaneModeCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "PlaneCircularModeCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "PipeModeCube",
            0x4,
            createManager< AreaObjMgr >,
        },
        {
            "TowerModeCylinder",
            0x4,
            createManager< AreaObjMgr >,
        },
        {
            "ShadeCube",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "PullBackCube",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "PullBackCylinder",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "RestartCube",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "ChangeBgmCube",
            0x20,
            createManager< AreaObjMgr >,
        },
        {
            "BgmProhibitArea",
            0x4,
            createManager< AreaObjMgr >,
        },
        {
            "SoundEmitterCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "SoundEmitterSphere",
            0x8,
            createManager< AreaObjMgr >,
        },
        {
            "PlaneCollisionCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "ForbidTriangleJumpCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "ForbidWaterSearchCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "QuakeEffectArea",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "HazeCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "AudioEffectArea",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "BigBubbleGoalArea",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "SunLightArea",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "GlaringLightArea",
            0x40,
            createManager< GlaringLightAreaMgr >,
        },
        {
            "ViewGroupCtrlCube",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "LensFlareArea",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "CameraRepulsiveArea",
            0x80,
            createManager< AreaObjMgr >,
        },
        {
            "LightArea",
            0x80,
            createManager< LightAreaHolder >,
        },
        {
            "FallsCube",
            0x20,
            createManager< AreaObjMgr >,
        },
        {
            "MercatorCube",
            0x1,
            createManager< AreaObjMgr >,
        },
        {
            "AstroChangeStageCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "ImageEffectArea",
            0x20,
            createManager< ImageEffectAreaMgr >,
        },
        {
            "BlueStarGuidanceCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "TicoSeedGuidanceCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "MessageArea",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "SmokeEffectColorArea",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "BeeWallShortDistArea",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "ExtraWallCheckArea",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "ExtraWallCheckCylinder",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "SpinGuidanceCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "HipDropGuidanceCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "TamakoroMoveGuidanceCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "TamakoroJumpGuidanceCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "BigBubbleGuidanceCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "HeavySteeringCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "NonSleepCube",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "AreaMoveSphere",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "DodoryuClosedCylinder",
            0x8,
            createManager< AreaObjMgr >,
        },
        {
            "DashChargeCylinder",
            0x8,
            createManager< AreaObjMgr >,
        },
        {
            "PlayerSeArea",
            0x8,
            createManager< AreaObjMgr >,
        },
        {
            "RasterScrollCube",
            0x8,
            createManager< AreaObjMgr >,
        },
        {
            "OnimasuCube",
            0x20,
            createManager< AreaObjMgr >,
        },
        {
            "ForbidJumpCube",
            0x8,
            createManager< AreaObjMgr >,
        },
        {
            "CollisionArea",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "AstroOverlookArea",
            0x8,
            createManager< AreaObjMgr >,
        },
        {
            "CelestrialSphere",
            0x4,
            createManager< AreaObjMgr >,
        },
        {
            "MirrorArea",
            0x10,
            createManager< AreaObjMgr >,
        },
        {
            "DarkMatterCube",
            0x40,
            createManager< AreaObjMgr >,
        },
        {
            "DarkMatterCylinder",
            0x20,
            createManager< AreaObjMgr >,
        },
    };
};  // namespace

AreaObjContainer::AreaObjContainer(const char* pName) : NameObj(pName) {
    mNumManagers = 0;
    // 3DS: all remembered getManager answers start empty.
#ifdef __3DS__
    memset(mManagerCache3DS, 0, sizeof(mManagerCache3DS));
#endif
}

void AreaObjContainer::init(const JMapInfoIter& rIter) {
    for (u32 i = 0; i < ARRAY_SIZE(::cCreateTable); i++) {
        const Name2CreateManagerFunc* pName2CreateManagerFunc = &::cCreateTable[i];
        AreaObjMgr* mgr = pName2CreateManagerFunc->mCreateFunc(pName2CreateManagerFunc->_4, pName2CreateManagerFunc->mName);
        mgr->init(JMapInfoIter());
        s32 num = mNumManagers;
        mNumManagers++;
        mManagerArray[num] = mgr;
    }
}

AreaObjMgr* AreaObjContainer::getManager(const char* pName) const {
    // 3DS: answer from the remembered slot of this name pointer when the saved name equals the
    // asked one (the answer depends only on the name text). Otherwise scan as on the Wii and
    // remember the manager found. A name of 32 bytes or more, or a failed scan, is not remembered.
#ifdef __3DS__
    ManagerCache3DS& rSlot = mManagerCache3DS[(reinterpret_cast< uintptr_t >(pName) >> 2) & 15];
    if (rSlot.mName == pName && strcmp(rSlot.mCopy, pName) == 0) {
        return rSlot.mManager;
    }

    AreaObjMgr* const* pEnd = mManagerArray + mNumManagers;
    AreaObjMgr* const* pFound = std::find_if(mManagerArray, pEnd, std::binder2nd< IsManagerName, const char* >(IsManagerName(), pName));
    size_t nameLen = strlen(pName);
    if (pFound != pEnd && nameLen < sizeof(rSlot.mCopy)) {
        memcpy(rSlot.mCopy, pName, nameLen + 1);
        rSlot.mManager = *pFound;
        rSlot.mName = pName;
    }
    return *pFound;
#else
    return *std::find_if(mManagerArray, mManagerArray + mNumManagers, std::binder2nd< IsManagerName, const char* >(IsManagerName(), pName));
#endif
}

AreaObj* AreaObjContainer::getAreaObj(const char* pName, const TVec3f& rVec) const {
    return getManager(pName)->find_in(rVec);
}

namespace MR {
    AreaObjContainer* getAreaObjContainer() {
        return MR::getSceneObj< AreaObjContainer >(SceneObj_AreaObjContainer);
    }
};  // namespace MR
