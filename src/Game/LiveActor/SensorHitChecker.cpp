// 3DS: SysTimer3DS.hpp, the profile timers.
#ifdef __3DS__
#include <SysTimer3DS.hpp>
#endif
#include "Game/LiveActor/SensorHitChecker.hpp"
#include "Game/LiveActor/HitSensor.hpp"
#ifdef __3DS__
#include "Game/LiveActor/LiveActor.hpp"
#endif
#include "Game/Scene/SceneFunction.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Util/ActorSensorUtil.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/ObjUtil.hpp"

SensorGroup::SensorGroup(int maxSensors, const char* pName) {
    mMaxSensors = maxSensors;
    mSensorCount = 0;
    mSensors = nullptr;
    mSensors = new HitSensor*[maxSensors];

    for (s32 i = 0; i < mMaxSensors; i++) {
        mSensors[i] = nullptr;
    }
}

void SensorGroup::add(HitSensor* pSensor) {
    mSensors[mSensorCount] = pSensor;
    mSensorCount++;
    pSensor->mSensorGroup = this;
}

void SensorGroup::remove(HitSensor* pSensor) {
    for (s32 i = 0; i < mSensorCount; i++) {
        if (mSensors[i] == pSensor) {
            u32 count = mSensorCount - 1;
            mSensors[i] = mSensors[count];
            mSensorCount--;
            break;
        }
    }
}

void SensorGroup::clear() const {
    for (s32 i = 0; i < mSensorCount; i++) {
        mSensors[i]->mSensorCount = 0;
    }
}

void SensorHitChecker::init(const JMapInfoIter& rIter) {
    MR::connectToScene(this, MR::MovementType_SensorHitChecker, MR::CalcAnimType_None, MR::DrawBufferType_None, MR::DrawType_None);
}

void SensorHitChecker::initGroup(HitSensor* pSensor) {
    if (MR::isSensorPlayer(pSensor)) {
        pSensor->mSensorGroup = mPlayerGroup;
    } else if (MR::isSensorRide(pSensor)) {
        pSensor->mSensorGroup = mRideGroup;
    } else if (pSensor->isType(ATYPE_EYE)) {
        pSensor->mSensorGroup = mEyeGroup;
    } else if (pSensor->isType(ATYPE_COIN) || pSensor->isType(ATYPE_STAR_PIECE) || pSensor->isType(ATYPE_ENEMY_SIMPLE) ||
               pSensor->isType(ATYPE_MAP_OBJ_SIMPLE) || pSensor->isType(ATYPE_PLAYER_AUTO_JUMP) || MR::isSensorRush(pSensor) ||
               MR::isSensorAutoRush(pSensor)) {
        pSensor->mSensorGroup = mSimpleGroup;
    } else {
        if (MR::isSensorMapObj(pSensor)) {
            pSensor->mSensorGroup = mMapObjGroup;
        } else {
            pSensor->mSensorGroup = mCharacterGroup;
        }
    }
}

#ifdef __3DS__
// ##############################################################################################
// # The sensors that can touch something                                                       #
// #                                                                                            #
// # The game walks 14 pairs of groups, and asks each time whether each sensor and its actor    #
// # are awake. Nothing changes that while it does, so the answer is taken once, with the place #
// # and the size: 24 bytes for each sensor awake, in the order of its group. Above the room    #
// # there is for them the game's own walk is left to do it.                                    #
// ##############################################################################################
namespace {
    struct Awake {
        f32 x, y, z, radius;
        const LiveActor* host;
        HitSensor* sensor;
    };
    Awake sAwake[512];

    struct AwakeGroup {
        const Awake* begin;
        const Awake* end;
    };

    // The sensors of a group from pNext on, or false when there is no room.
    bool takeAwake(const SensorGroup* pGroup, AwakeGroup* pAwake, Awake** ppNext) {
        Awake* next = *ppNext;
        pAwake->begin = next;
        for (s32 i = 0; i < pGroup->mSensorCount; i++) {
            HitSensor* const sensor = pGroup->mSensors[i];
            if (sensor->isValid() && !sensor->mHost->mFlag.mIsClipped) {
                if (next == sAwake + ARRAY_SIZE(sAwake)) {
                    return false;
                }
                const TVec3f& position = sensor->mPosition;
                *next++ = {position.x, position.y, position.z, sensor->mRadius, sensor->mHost, sensor};
            }
        }
        pAwake->end = *ppNext = next;
        return true;
    }

    // SensorHitChecker::checkAttack of a sensor with those from other on.
    inline void touch(const Awake& rOne, const Awake* other, const Awake* end) {
        const f32 x = rOne.x, y = rOne.y, z = rOne.z, radius = rOne.radius;
        for (; other != end; other++) {
            const f32 xPos = x - other->x, yPos = y - other->y, zPos = z - other->z;
            const f32 totalSize = radius + other->radius;
            if (xPos * xPos + yPos * yPos + zPos * zPos >= totalSize * totalSize || rOne.host == other->host) {
                continue;
            }
            if (!other->sensor->isType(ATYPE_EYE)) {
                rOne.sensor->addHitSensor(other->sensor);
            }
            if (!rOne.sensor->isType(ATYPE_EYE)) {
                other->sensor->addHitSensor(rOne.sensor);
            }
        }
    }

    void touchGroups(const AwakeGroup& rOne, const AwakeGroup& rTwo) {
        for (const Awake* one = rOne.begin; one != rOne.end; one++) {
            touch(*one, rTwo.begin, rTwo.end);
        }
    }
};  // namespace
#endif

void SensorHitChecker::movement() {
    // 3DS: profile timing (SysTimer3DS.hpp, type 44).
#ifdef __3DS__
    SysTimer3DS timer3DS(44);
#endif
    mPlayerGroup->clear();
    mRideGroup->clear();
    mEyeGroup->clear();
    mSimpleGroup->clear();
    mMapObjGroup->clear();
    mCharacterGroup->clear();
#ifdef __3DS__
    AwakeGroup player, ride, eye, simple, mapObj, character;
    Awake* next = sAwake;
    if (takeAwake(mPlayerGroup, &player, &next) && takeAwake(mRideGroup, &ride, &next) && takeAwake(mEyeGroup, &eye, &next) &&
        takeAwake(mSimpleGroup, &simple, &next) && takeAwake(mMapObjGroup, &mapObj, &next) && takeAwake(mCharacterGroup, &character, &next)) {
        touchGroups(player, character);
        touchGroups(player, mapObj);
        touchGroups(player, ride);
        touchGroups(player, simple);
        touchGroups(player, eye);
        touchGroups(ride, character);
        touchGroups(ride, mapObj);
        touchGroups(ride, simple);
        touchGroups(ride, eye);
        touchGroups(eye, character);
        touchGroups(eye, mapObj);
        touchGroups(eye, simple);
        touchGroups(character, mapObj);
        for (const Awake* one = character.begin; one != character.end; one++) {
            touch(*one, one, character.end);
        }
        return;
    }
#endif
    doObjColGroup(mPlayerGroup, mCharacterGroup);
    doObjColGroup(mPlayerGroup, mMapObjGroup);
    doObjColGroup(mPlayerGroup, mRideGroup);
    doObjColGroup(mPlayerGroup, mSimpleGroup);
    doObjColGroup(mPlayerGroup, mEyeGroup);
    doObjColGroup(mRideGroup, mCharacterGroup);
    doObjColGroup(mRideGroup, mMapObjGroup);
    doObjColGroup(mRideGroup, mSimpleGroup);
    doObjColGroup(mRideGroup, mEyeGroup);
    doObjColGroup(mEyeGroup, mCharacterGroup);
    doObjColGroup(mEyeGroup, mMapObjGroup);
    doObjColGroup(mEyeGroup, mSimpleGroup);
    doObjColGroup(mCharacterGroup, mMapObjGroup);
    doObjColInSameGroup(mCharacterGroup);
}

void SensorHitChecker::doObjColGroup(SensorGroup* pGroup1, SensorGroup* pGroup2) const {
    HitSensor* curGroup1Sensor;
    HitSensor* curGroup2Sensor;
    s32 group1SensorCount = pGroup1->mSensorCount;
    for (s32 i = 0; i < group1SensorCount; i++) {
        curGroup1Sensor = pGroup1->mSensors[i];
        bool group1Sensorvalidated = curGroup1Sensor->mValidByHost && curGroup1Sensor->mValidBySystem;

        if (group1Sensorvalidated && !MR::isClipped(curGroup1Sensor->mHost)) {
            s32 group2SensorCount = pGroup2->mSensorCount;
            for (s32 x = 0; x < group2SensorCount; x++) {
                curGroup2Sensor = pGroup2->mSensors[x];
                bool group2Validated = curGroup2Sensor->mValidByHost && curGroup2Sensor->mValidBySystem;

                if (group2Validated && !MR::isClipped(curGroup2Sensor->mHost)) {
                    checkAttack(curGroup1Sensor, curGroup2Sensor);
                }
            }
        }
    }
}

void SensorHitChecker::doObjColInSameGroup(SensorGroup* pSensorGroup) const {
    HitSensor* pFirstSensor;
    HitSensor* pSecondSensor;
    s32 sensorGroupCount = pSensorGroup->mSensorCount;
    for (s32 i = 0; i < sensorGroupCount; i++) {
        pFirstSensor = pSensorGroup->mSensors[i];
        bool isFirstSensorValid = pFirstSensor->mValidByHost && pFirstSensor->mValidBySystem;

        if (isFirstSensorValid && !MR::isClipped(pFirstSensor->mHost)) {
            for (s32 x = i; x < sensorGroupCount; x++) {
                pSecondSensor = pSensorGroup->mSensors[x];
                bool isSecondSensorValid = pSecondSensor->mValidByHost && pSecondSensor->mValidBySystem;

                if (isSecondSensorValid && !MR::isClipped(pSecondSensor->mHost)) {
                    checkAttack(pFirstSensor, pSecondSensor);
                }
            }
        }
    }
}

void SensorHitChecker::checkAttack(HitSensor* pSensor1, HitSensor* pSensor2) const {
    if (pSensor1->mHost != pSensor2->mHost) {
        f32 xPos = pSensor1->mPosition.x - pSensor2->mPosition.x;
        f32 yPos = pSensor1->mPosition.y - pSensor2->mPosition.y;
        f32 zPos = pSensor1->mPosition.z - pSensor2->mPosition.z;
        f32 totalSize = pSensor1->getRadius() + pSensor2->getRadius();

        if (!((((xPos * xPos) + (yPos * yPos)) + (zPos * zPos)) >= (totalSize * totalSize))) {
            if (!pSensor2->isType(ATYPE_EYE)) {
                pSensor1->addHitSensor(pSensor2);
            }

            if (!pSensor1->isType(ATYPE_EYE)) {
                pSensor2->addHitSensor(pSensor1);
            }
        }
    }
}

namespace MR {
    void initHitSensorGroup(HitSensor* pSensor) {
        MR::getSceneObj< SensorHitChecker >(SceneObj_SensorHitChecker)->initGroup(pSensor);
    }
};  // namespace MR

SensorHitChecker::~SensorHitChecker() {
}

SensorHitChecker::SensorHitChecker(const char* pName) : NameObj(pName) {
    mPlayerGroup = nullptr;
    mRideGroup = nullptr;
    mEyeGroup = nullptr;
    mSimpleGroup = nullptr;
    mMapObjGroup = nullptr;
    mCharacterGroup = nullptr;

    mPlayerGroup = new SensorGroup(0x10, "Player");
    mRideGroup = new SensorGroup(0x80, "Ride");
    mEyeGroup = new SensorGroup(0x200, "Eye");
    mSimpleGroup = new SensorGroup(0x800, "Simple");
    mMapObjGroup = new SensorGroup(0x400, "MapObj");
    mCharacterGroup = new SensorGroup(0x400, "Character");
}
