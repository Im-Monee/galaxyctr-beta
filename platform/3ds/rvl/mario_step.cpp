// ##############################################################################################
// # The questions of Mario's step                                                              #
// #                                                                                            #
// # At every step Mario asks about 200 times whether a certain animation is on, always by its  #
// # name, and 40 times which way is down, which alone took 10 other questions. Each of them    #
// # went through 3 or 4 functions. Here the answers come straight from Mario's own data, and   #
// # are the same. The linker puts the functions below in the place of the game's               #
// # (tools/3ds/configure.py, "rule link"). Test: tools/3ds/tests/game, and the hashes of       #
// # tests/world.                                                                               #
// ##############################################################################################
#include "Game/Animation/XanimeCore.hpp"
#include "Game/Animation/XanimePlayer.hpp"
#include "Game/Animation/XanimeResource.hpp"
#include "Game/Map/HitInfo.hpp"
#include "Game/Map/OceanSphere.hpp"
#include "Game/Map/WaterAreaHolder.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Player/Mario.hpp"
#include "Game/Player/MarioActor.hpp"
#include "Game/Player/MarioAnimator.hpp"
#include "Game/Player/MarioDamage.hpp"
#include "Game/Player/MarioFaint.hpp"
#include "Game/Player/MarioState.hpp"
#include "Game/Player/MarioSwim.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/ModelUtil.hpp"
#include "JSystem/J3DGraphAnimator/J3DModel.hpp"
#include "JSystem/J3DGraphAnimator/J3DModelData.hpp"
#include "around.hpp"
#include "host.h"
#include <cstring>

// The linker's names: NAME(__real_) is the game's function, NAME(__wrap_) the one here.
#define IS_ANIMATION_RUN(way) way##_ZNK11MarioModule14isAnimationRunEPKc
#define IS_INPUT_DISABLE(way) way##_ZNK11MarioModule14isInputDisableEv
#define GET_GRAVITY_VEC(way) way##_ZNK5Mario13getGravityVecEv

extern "C" {

extern const char __exidx_start[];  // where the program's constant data ends
extern const char __end__[];        // where the program itself ends

bool IS_ANIMATION_RUN(__real_)(const MarioModule*, const char*);
bool IS_INPUT_DISABLE(__real_)(const MarioModule*);
const TVec3f* GET_GRAVITY_VEC(__real_)(const Mario*);

}  // extern "C"

// ##############################################################################################
// # The animation that is on                                                                   #
// #                                                                                            #
// # Mario's animations are groups of a list written in the program (marioAnimeTable), so the   #
// # place of a name in the list is the same for ever, for Luigi too. What plays is looked at   #
// # once and kept until it changes, with what the questions below ask about it. The game's own #
// # way answers when it plays a file by itself, or the arms have an animation of their own.    #
// ##############################################################################################
static struct {
    const XanimeGroupInfo* group;
    u32 place;  // in the list, from 1
    bool isHardLanding, isDamageInWater, stopsInput;
    // The names asked for, see "Whether an animation is on".
    u32 names[64][4] __attribute__((aligned(32)));
} sOn __attribute__((aligned(32)));

static inline bool isStillOn(const MarioAnimator* pAnimator) {
    return !pAnimator->_6C && pAnimator->mXanimePlayer->mCurrentAnimation == sOn.group;
}

static __attribute__((noinline)) bool lookAgain(const MarioAnimator* pAnimator) {
    const XanimePlayer* const player = pAnimator->mXanimePlayer;
    const XanimeGroupInfo* const group = player->mCurrentAnimation;
    const char* const address = reinterpret_cast< const char* >(group);
    if (address == nullptr || address >= __end__ || pAnimator->_6C) {
        return false;
    }
    const XanimeResourceTable* const table = player->mResourceTable;
    sOn.isHardLanding = group == table->getGroupInfo("ハード着地");
    sOn.isDamageInWater = group == table->getGroupInfo("水上ダメージ中");
    sOn.stopsInput = sOn.isHardLanding || group == table->getGroupInfo("中ダメージ着地") ||
                     group == table->getGroupInfo("中後ダメージ着地") ||
                     group == table->getGroupInfo("ステージインB");
    sOn.place = group - table->mGroupInfos + 1;
    sOn.group = group;
    return true;
}

// ##############################################################################################
// # Whether an animation is on                                                                 #
// #                                                                                            #
// # A name written in the program is told by its address, a multiple of 4. Each word is the    #
// # address x 128 plus the place of its group in the list, or NO_GROUP: the program is smaller #
// # than the 32 MB this has room for. The names of a function follow one another in the        #
// # program and get asked together, so they are kept together here too.                        #
// ##############################################################################################
static const u32 NO_GROUP = 511;

static inline u32* namesNear(uintptr_t address) {
    return sOn.names[(address >> 5 ^ address >> 10) % 64];
}

static __attribute__((noinline)) bool isOnFirstTime(const MarioModule* self, const char* pName) {
    const XanimeResourceTable* const table = self->mActor->mMarioAnim->mResourceTable;
    const XanimeGroupInfo* const group = table->getGroupInfo(pName);
    const u32 place = group != nullptr ? group - table->mGroupInfos + 1 : NO_GROUP;
    const uintptr_t address = reinterpret_cast< uintptr_t >(pName);
    u32* const names = namesNear(address);
    names[3] = names[2];
    names[2] = names[1];
    names[1] = names[0];
    names[0] = address << 7 | place;
    return place == sOn.place;
}

static __attribute__((noinline)) bool isAnotherOn(const MarioModule* self, const char* pName) {
    return lookAgain(self->mActor->mMarioAnim) ? self->isAnimationRun(pName) :
                                                 IS_ANIMATION_RUN(__real_)(self, pName);
}

extern "C" bool IS_ANIMATION_RUN(__wrap_)(const MarioModule* self, const char* pName) {
    const uintptr_t address = reinterpret_cast< uintptr_t >(pName);
    if (address - 1 >= reinterpret_cast< uintptr_t >(__exidx_start) - 1 || address % 4 != 0) {
        return IS_ANIMATION_RUN(__real_)(self, pName);
    }
    if (!isStillOn(self->mActor->mMarioAnim)) {
        return isAnotherOn(self, pName);
    }
    const u32* const names = namesNear(address);
    u32 place;
    if ((place = names[0] ^ address << 7) <= NO_GROUP ||
        (place = names[1] ^ address << 7) <= NO_GROUP ||
        (place = names[2] ^ address << 7) <= NO_GROUP ||
        (place = names[3] ^ address << 7) <= NO_GROUP) {
        return place == sOn.place;
    }
    return isOnFirstTime(self, pName);
}

// ##############################################################################################
// # Which way is down, and whether the buttons count                                           #
// #                                                                                            #
// # Mario's states are a list, mostly of 1. No question here changes anything, so the ones     #
// # that cost least come first.                                                                #
// ##############################################################################################
// Mario::isDamaging
static inline bool isDamaging(const Mario* self) {
    if (sOn.isDamageInWater || self->_41E || self->mMovementStates._1B ||
        self->mMovementStates._27 || self->mMovementStates._2C || self->_10.jumping ||
        self->_10._14 || self->_10._18) {
        return true;
    }
    if (self->_97C == nullptr) {
        return false;
    }
    switch (self->_97C->mStatusId) {
    case MarioStatus_FireDamage:
    case MarioStatus_FireDance:
    case MarioStatus_FireRun:
    case MarioStatus_Paralyze:
    case MarioStatus_AbyssDamage:
    case MarioStatus_Freeze:
    case MarioStatus_Crush:
        return true;
    case MarioStatus_Damage:
        return self->mDamage->_12;
    case MarioStatus_Faint:
        return self->mFaint->mTookDamage;
    default:
        return false;
    }
}

static __attribute__((noinline)) const TVec3f* getAnotherGravity(const Mario* self) {
    return lookAgain(self->mActor->mMarioAnim) ? self->getGravityVec() :
                                                 GET_GRAVITY_VEC(__real_)(self);
}

extern "C" const TVec3f* GET_GRAVITY_VEC(__wrap_)(const Mario* self) {
    const MarioActor* const actor = self->mActor;
    if (!isStillOn(actor->mMarioAnim)) {
        return getAnotherGravity(self);
    }
    bool swims = false, flies = false;
    for (const MarioState* state = self->_97C; state != nullptr; state = state->_8) {
        const u32 status = state->mStatusId;
        if (status == MarioStatus_Bump || status == MarioStatus_Climb) {
            return &self->_790;
        }
        swims |= status == MarioStatus_Swim || status == MarioStatus_Foo;
        flies |= status == MarioStatus_Blown || status == MarioStatus_13;
    }
    // The floors MarioModule::isSlipFloorCode says no to.
    const u32 floor = self->_960;
    const bool holds = floor < 32 && (0x40702008u >> floor & 1) != 0;
    if (holds && self->mMovementStates._1) {
        if (actor->mBeeWallWalk != 0 || sOn.isHardLanding ||
            (self->_3CE < 0x10 && self->_3BC > 3 && !self->mMovementStates._B)) {
            return &self->mAirGravityVec;
        }
        if (self->_1C._13 && self->_1C._14 && !MR::isNearZero(self->_374)) {
            return &self->_374;
        }
    }
    if (swims) {
        return self->mSwim->mWaterDepth >= -150.0f && self->mDrawStates._F &&
                       !MR::isNearZero(self->_38C) ?
                   &self->_38C :
                   &self->mAirGravityVec;
    }
    // In the first 8 steps of a jump the ground's, unless something else moves him.
    if (holds && self->_3BC < 8 && self->mMovementStates.jumping && !flies &&
        !self->mMovementStates._22 && self->_430 != 0xC && self->_430 != 0xD &&
        self->_430 != 5 && actor->_334 == 0 && actor->mPlayerMode != PlayerMode_Hopper &&
        actor->mPlayerMode != PlayerMode_Teresa && !isDamaging(self)) {
        return &self->_374;
    }
    return &self->mAirGravityVec;
}

extern "C" bool IS_INPUT_DISABLE(__wrap_)(const MarioModule* self) {
    const MarioActor* const actor = self->mActor;
    if (!isStillOn(actor->mMarioAnim) && !lookAgain(actor->mMarioAnim)) {
        return IS_INPUT_DISABLE(__real_)(self);
    }
    const Mario* const mario = actor->mMario;
    for (const MarioState* state = mario->_97C; state != nullptr; state = state->_8) {
        if (state->mStatusId == MarioStatus_FpView) {
            return true;
        }
    }
    return sOn.stopsInput || mario->mMovementStates._22 || actor->_3C0;
}

extern bool gMarioAsks, gMovedPartsOnly;  // collision.cpp

// ##############################################################################################
// # Only floor around Mario                                                                    #
// #                                                                                            #
// # At every step Mario also looks for walls, a ceiling, something that crushes him, something #
// # at his head or in his body and a step in front of him. On open ground all of it says "no", #
// # after 25 questions through 600 functions, and those do not fit in the console's cache.     #
// # Here the triangles near him are read once. When all of them are floor under his feet, the  #
// # 7 checks below do only what they leave behind on a "no". In any other case the game's own  #
// # check runs. Test: -DCOLLISION_CHECK runs both and compares every number of Mario.          #
// ##############################################################################################
static struct {
    TVec3f center;
    f32 radius;  // 0: not looked at in this step
    u32 count;
    TriangleNear triangles[32];
} sFloor;

// Whether what is known of the triangles near him covers this ball. Looks at them if not.
static bool knowsFloor(const Mario* self, const TVec3f& rCenter, f32 radius) {
    for (u32 i = 0; i < 2; i++) {
        const f32 left = sFloor.radius - (radius > BEHIND ? radius : BEHIND);
        const TVec3f to(rCenter - sFloor.center);
        if (left > 0.0f && to.dot(to) < left * left) {
            return sFloor.count != UNKNOWN_NEAR;
        }
        if (i == 0) {
            sFloor.center = self->mPosition + self->mHeadVec * 62.0f;
            sFloor.radius = 128.0f;
            sFloor.count = rvlTrianglesNear(sFloor.center, sFloor.radius, sFloor.triangles,
                                            ARRAY_SIZE(sFloor.triangles));
        }
    }
    return false;
}

// Whether the ball may touch the triangle, and how high it is over its plane.
static bool mayTouch(const TriangleNear& rTriangle, const TVec3f& rCenter, f32 radius,
                     f32* pHeight) {
    *pHeight = rTriangle.normal.dot(rCenter) - rTriangle.plane;
    const f32 reach = rTriangle.radius + (BEHIND > radius ? BEHIND : radius) + 1.0f;
    const TVec3f to(rCenter - rTriangle.center);
    return *pHeight < radius + 1.0f && *pHeight > -BEHIND - 1.0f && to.dot(to) < reach * reach;
}

// All that this ball can touch looks up by at least this much.
static bool isFloorOnly(const Mario* self, const TVec3f& rCenter, f32 radius, const TVec3f& rUp,
                        f32 least) {
    if (!knowsFloor(self, rCenter, radius)) {
        return false;
    }
    for (u32 i = 0; i < sFloor.count; i++) {
        const TriangleNear& triangle = sFloor.triangles[i];
        f32 height;
        if (triangle.normal.dot(rUp) < least && mayTouch(triangle, rCenter, radius, &height)) {
            return false;
        }
    }
    return true;
}

static bool isBaseFree(const Mario* self) {
    if (!knowsFloor(self, self->mPosition, 1.0f)) {
        return false;
    }
    for (u32 i = 0; i < sFloor.count; i++) {
        const TriangleNear& triangle = sFloor.triangles[i];
        f32 height;
        if (!mayTouch(triangle, self->mPosition, 1.0f, &height)) {
            continue;
        }
        // A side or a corner is noted, and a face he goes into pushes him out.
        const u8 flag = rvlTouch(triangle, self->mPosition, 1.0f);
        if (flag > 1 || (flag == 1 && triangle.normal.dot(self->_16C) < -0.7f)) {
            return false;
        }
    }
    return true;
}

static bool isHeadFree(const Mario* self) {
    if (self->isStatusActive(MarioStatus_Damage) || self->mMovementStates._3E ||
        self->getPlayerMode() == PlayerMode_Bee || self->isSwimming()) {
        return false;
    }
    const f32 height = self->mMovementStates._A ? 50.0f : 110.0f;
    const TVec3f center(self->mPosition - *self->getGravityVec() * height);
    if (!knowsFloor(self, center, 40.0f)) {
        return false;
    }
    for (u32 i = 0; i < sFloor.count; i++) {
        f32 above;
        if (mayTouch(sFloor.triangles[i], center, 40.0f, &above) &&
            rvlTouch(sFloor.triangles[i], center, 40.0f) != 0) {
            return false;
        }
    }
    return true;
}

static bool isFieldEmpty(const Mario* self) {
    if (self->isSwimming() || self->mMovementStates._37) {
        return false;
    }
    const bool isLow = self->mMovementStates._A;
    const TVec3f up(-self->getAirGravityVec());
    // A floor of 45 degrees or less is left out by the game.
    const f32 first = isLow ? 40.0f : 50.0f;
    return isFloorOnly(self, self->mPosition + up * first, first, up, 0.72f) &&
           (isLow || isFloorOnly(self, self->mPosition + up * 100.0f, 50.0f, up, 0.72f));
}

static u32 sSteps;  // of Mario

static bool isCeilingFree(const Mario* self) {
    // Asked twice a step, from the same place.
    static TVec3f sPosition, sDown;
    static u32 sStep;
    static bool sIsFree;
    const TVec3f& down = self->getAirGravityVec();
    if (self->isStatusActive(MarioStatus_Hang)) {
        return false;
    }
    if (sStep != sSteps || memcmp(&sPosition, &self->mPosition, sizeof(TVec3f)) != 0 ||
        memcmp(&sDown, &down, sizeof(TVec3f)) != 0) {
        sStep = sSteps;
        sPosition = self->mPosition;
        sDown = down;
        sIsFree = rvlIsLineFree(self->mPosition + down * 30.0f, -down * 230.0f);
    }
    return sIsFree;
}

// The floor he touches, when there is no wall: how it tilts him.
static struct {
    bool tilts;
    TVec3f normal;
} sSlope;

static bool isWallFree(const Mario* self, const TVec3f& rCenter, f32 radius) {
    if (self->getPlayerMode() == PlayerMode_Teresa || !knowsFloor(self, rCenter, radius)) {
        return false;
    }
    const TriangleNear* touched[16];
    u32 count = 0;
    f32 least = 180.0f, most = 0.0f;
    const TriangleNear *lowest = nullptr, *steepest = nullptr;
    for (u32 i = 0; i < sFloor.count; i++) {
        const TriangleNear& triangle = sFloor.triangles[i];
        f32 height;
        if (!mayTouch(triangle, rCenter, radius, &height)) {
            continue;
        }
        const u8 flag = rvlTouch(triangle, rCenter, radius);
        if (flag == 0) {
            continue;
        }
        if (count == ARRAY_SIZE(touched)) {
            return false;
        }
        touched[count++] = &triangle;
        const f32 angle = self->calcAngleD(triangle.normal);
        if (angle < least) {
            least = angle;
            lowest = &triangle;
        }
        if (angle > most) {
            most = angle;
            steepest = &triangle;
        }
        if (most > 55.0f || height <= 0.0f || triangle.normal.dot(self->_368) < 0.9f ||
            triangle.normal.dot(self->mHeadVec) < 0.55f) {
            return false;
        }
        // In front of him he would step on it. A face is touched straight down on it, a side no
        // farther from there than this.
        const f32 ahead = -triangle.normal.dot(self->mFrontVec);
        const f32 down = flag == 1 || height >= radius ? 1.0f : height / radius;
        if (ahead * down + MR::sqrt((1.0f - ahead * ahead) * (1.0f - down * down)) > 0.7f) {
            return false;
        }
    }
    sSlope.tilts = false;
    if (count == 0) {
        return true;
    }
    // Two angles to the vertical that differ by more than 5 degrees tilt him, if he stands on
    // the ground also that one.
    f32 ground = least;
    if (self->mMovementStates._1) {
        ground = self->calcAngleD(self->_368);
    }
    const f32 low = ground < least ? ground : least, high = ground > most ? ground : most;
    if (high - low < 4.9f) {
        return true;
    }
    if (high - low < 5.1f || !self->mMovementStates._1 || self->mMovementStates._37) {
        return false;
    }
    const TriangleNear* const tilting = high > ground ? steepest : lowest;
    const f32 angle = high > ground ? most : least;
    for (u32 i = 0; i < count; i++) {  // which of 2 alike is up to the game
        if (touched[i] != tilting &&
            MR::isNearZero(self->calcAngleD(touched[i]->normal) - angle, 0.01f)) {
            return false;
        }
    }
    Triangle triangle;
    triangle.fillData(tilting->parts, tilting->index - 1, nullptr);
    sSlope.tilts = high < 80.0f && high - low < 60.0f;
    sSlope.normal = *triangle.getNormal(0);
    return true;
}

static bool isPressFree(const Mario* self) {
    const Mario::MovementStates& states = self->mMovementStates;
    if (states._8 || states._19 || states._1A || states._32 || self->_72C < 200.0f ||
        self->isStatusActive(MarioStatus_Hang) || self->_5FC != nullptr || self->isSwimming()) {
        return false;
    }
    const f32 side = states._A ? 40.0f : 70.0f, radius = states._A ? 50.0f : 80.0f;
    const TVec3f center(self->mPosition + self->mHeadVec * side);
    if (!isFloorOnly(self, center, radius, self->mHeadVec, 0.4f) || !isCeilingFree(self)) {
        return false;
    }
    TVec3f position(self->mPosition);
    if (!self->mActor->_390) {
        position += self->mVelocity;
    }
    const TVec3f up(-*self->getGravityVec());
    return rvlIsLineFree(position - up * 10.0f, up * (states._A ? 80.0f : 160.0f));
}

static bool isFrontFree(const Mario* self) {
    if (self->mMovementStates._8) {
        return false;
    }
    const TVec3f& down = *self->getGravityVec();
    TVec3f direction(self->mFrontVec * 100.0f);
    if (self->mMovementStates._F && !MR::isNearZero(self->_328)) {
        MR::vecKillElement(self->_328, down, &direction);
        direction.setLength(200.0f);
    }
    return rvlIsLineFree(self->mPosition - down * 8.0f, direction);
}

// None of the round seas is within 1000 units. The nearest is looked for again when he has
// come so far that it could be.
static bool isFarFromOceans(const WaterAreaHolder* pHolder, const TVec3f& rPos) {
    static struct {
        const WaterAreaHolder* holder;
        TVec3f from;
        f32 room;
    } sKnown;
    const TVec3f moved(rPos - sKnown.from);
    if (sKnown.holder != pHolder || moved.length() >= sKnown.room) {
        sKnown.holder = pHolder;
        sKnown.from = rPos;
        sKnown.room = 1.0e6f;
        for (s32 i = 0; i < pHolder->mNumOceanSpheres; i++) {
            const OceanSphere* const sea = pHolder->mOceanSpheres[i];
            const f32 radius =
                sea->mRadius > sea->mRadiusTarget ? sea->mRadius : sea->mRadiusTarget;
            const f32 room = PSVECDistance(&sea->mPosition, &rPos) - radius - 1000.0f;
            sKnown.room = room < sKnown.room ? room : sKnown.room;
        }
    }
    return sKnown.room > 0.0f;
}

// No water where he is, nor where he looks for its surface: in front of him and below.
static bool isWaterFar(const Mario* self) {
    const MarioSwim* const swim = self->mSwim;
    if (self->isStatusActive(MarioStatus_Swim) || self->isStatusActive(MarioStatus_Climb) ||
        self->_10._7 || swim->mSwimState != MarioSwim::SWIM_STATE_NONE || swim->_1B2 ||
        swim->mWaterDistanceTarget > 700.0f) {
        return false;
    }
    if (MR::isExistSceneObj(SceneObj_WaterAreaHolder)) {
        const WaterAreaHolder* const holder =
            MR::getSceneObj< WaterAreaHolder >(SceneObj_WaterAreaHolder);
        if (holder->mNumOceanBowls != 0 || holder->mNumOceanRings != 0 ||
            !isFarFromOceans(holder, self->mPosition)) {
            return false;
        }
    }
    return rvlIsFarFromAreas("Water", self->mPosition, 1000.0f);
}

#ifdef COLLISION_CHECK
// Both ways, from the same Mario. Counts how often the short one was taken.
u32 gMarioShort[9], gMarioLong[9];
template < typename Short, typename Game >
static void checkBoth(Mario* self, u32 number, const char* pName, Short way, Game game) {
    alignas(Mario) static u8 before[sizeof(Mario)], after[sizeof(Mario)];
    const u32 indices[3] = {self->_4D8->mIdx, self->_4DC->mIdx, self->_47C->mIdx};
    gMarioShort[number]++;
    memcpy(before, static_cast< void* >(self), sizeof(Mario));
    way();
    memcpy(after, static_cast< void* >(self), sizeof(Mario));
    const u32 left[3] = {self->_4D8->mIdx, self->_4DC->mIdx, self->_47C->mIdx};
    memcpy(static_cast< void* >(self), before, sizeof(Mario));
    self->_4D8->mIdx = indices[0];
    self->_4DC->mIdx = indices[1];
    self->_47C->mIdx = indices[2];
    game();
    for (u32 i = 0; i < sizeof(Mario); i += 4) {
        const u32 ours = *reinterpret_cast< u32* >(after + i);
        const u32 real = *reinterpret_cast< u32* >(reinterpret_cast< u8* >(self) + i);
        if (ours != real && (ours | real) != 0x80000000) {  // 0 and -0 are the same
            hostFatal("collision: %s, Mario's %lx is %08lx and not %08lx", pName, i, ours, real);
        }
    }
    if (left[0] != self->_4D8->mIdx || left[1] != self->_4DC->mIdx ||
        left[2] != self->_47C->mIdx) {
        hostFatal("collision: %s, a triangle", pName);
    }
}
#define SHORT_WAY(number, name, ours, real) \
    checkBoth(self, number, name, [&] { ours; }, [&] { real; })
#define LONG_WAY(number) gMarioLong[number]++
#else
#define SHORT_WAY(number, name, ours, real) \
    do {                                    \
        ours;                               \
    } while (0)
#define LONG_WAY(number)
#endif

extern "C" {

void __real__ZN5Mario19checkBaseTransPointEv(Mario*);
void __wrap__ZN5Mario19checkBaseTransPointEv(Mario* self) {
    if (gMarioAsks && isBaseFree(self)) {
        SHORT_WAY(0, "base", , __real__ZN5Mario19checkBaseTransPointEv(self));
        return;
    }
    LONG_WAY(0);
    __real__ZN5Mario19checkBaseTransPointEv(self);
}

void __real__ZN5Mario14checkHeadPointEv(Mario*);
void __wrap__ZN5Mario14checkHeadPointEv(Mario* self) {
    if (gMarioAsks && isHeadFree(self)) {
        SHORT_WAY(1, "head", , __real__ZN5Mario14checkHeadPointEv(self));
        return;
    }
    LONG_WAY(1);
    __real__ZN5Mario14checkHeadPointEv(self);
}

void __real__ZN5Mario13createAtFieldEbf(Mario*, bool, f32);
void __wrap__ZN5Mario13createAtFieldEbf(Mario* self, bool isForced, f32 radius) {
    if (gMarioAsks && !isForced && isFieldEmpty(self)) {
        SHORT_WAY(2, "field", self->_578 = 0,
                  __real__ZN5Mario13createAtFieldEbf(self, isForced, radius));
        return;
    }
    LONG_WAY(2);
    __real__ZN5Mario13createAtFieldEbf(self, isForced, radius);
}

f32 __real__ZN5Mario14calcDistToCeilEb(Mario*, bool);
f32 __wrap__ZN5Mario14calcDistToCeilEb(Mario* self, bool isSaved) {
    if (gMarioAsks && isCeilingFree(self)) {
        SHORT_WAY(3, "ceiling", if (isSaved) { self->_730 = nullptr; },
                  __real__ZN5Mario14calcDistToCeilEb(self, isSaved));
        return 200.0f;
    }
    LONG_WAY(3);
    return __real__ZN5Mario14calcDistToCeilEb(self, isSaved);
}

static void leaveWalls(Mario* self) {
    self->_4D8->mIdx = -1;
    self->_4DC->mIdx = -1;
    self->mMovementStates._8 = false;
    self->mMovementStates._19 = false;
    self->mMovementStates._1A = false;
    self->mMovementStates._32 = false;
    self->mMovementStates._33 = false;
    if (sSlope.tilts) {
        self->mDrawStates._F = true;
        self->_380 = sSlope.normal;
    }
    self->_38C = -self->_380;
    if (self->_400) {
        self->_400--;
        self->mMovementStates._8 = true;
    }
}

#define CHECK_ALL_WALL(way) way##_ZN5Mario12checkAllWallERKN9JGeometry5TVec3IfEEf
void CHECK_ALL_WALL(__real_)(Mario*, const TVec3f&, f32);
void CHECK_ALL_WALL(__wrap_)(Mario* self, const TVec3f& rCenter, f32 radius) {
    if (gMarioAsks && isWallFree(self, rCenter, radius)) {
        SHORT_WAY(4, "walls", leaveWalls(self),
                  CHECK_ALL_WALL(__real_)(self, rCenter, radius));
        return;
    }
    LONG_WAY(4);
    CHECK_ALL_WALL(__real_)(self, rCenter, radius);
}

bool __real__ZN5Mario16checkPressDamageEv(Mario*);
bool __wrap__ZN5Mario16checkPressDamageEv(Mario* self) {
    if (gMarioAsks && isPressFree(self)) {
        SHORT_WAY(5, "press", , __real__ZN5Mario16checkPressDamageEv(self));
        return false;
    }
    LONG_WAY(5);
    return __real__ZN5Mario16checkPressDamageEv(self);
}

bool __real__ZN5Mario14checkStartSwimEv(Mario*);
bool __wrap__ZN5Mario14checkStartSwimEv(Mario* self) {
    if (gMarioAsks && isWaterFar(self)) {
        SHORT_WAY(8, "swim", self->mSwim->mUpVec = -self->getAirGravityVec(),
                  __real__ZN5Mario14checkStartSwimEv(self));
        return false;
    }
    LONG_WAY(8);
    return __real__ZN5Mario14checkStartSwimEv(self);
}

static void leaveFront(Mario* self) {
    self->mMovementStates._15 = false;
    self->mMovementStates._39 = false;
    self->_47C->mIdx = -1;
    self->_4E0 = 0.0f;
}

void __real__ZN5Mario14calcFrontFloorEv(Mario*);
void __wrap__ZN5Mario14calcFrontFloorEv(Mario* self) {
    if (gMarioAsks && isFrontFree(self)) {
        SHORT_WAY(6, "front", leaveFront(self), __real__ZN5Mario14calcFrontFloorEv(self));
        return;
    }
    LONG_WAY(6);
    __real__ZN5Mario14calcFrontFloorEv(self);
}

}  // extern "C"

// ##############################################################################################
// # The triangles around Mario                                                                 #
// #                                                                                            #
// # While his step is on, collision.cpp keeps what is around him between one question and the  #
// # next. Everybody may use what is kept, but only Mario's questions choose the place.         #
// ##############################################################################################
extern "C" {

void __real__ZN5Mario6updateEv(Mario*);
void __wrap__ZN5Mario6updateEv(Mario* self) {
    gMarioAsks = true;
    sFloor.radius = 0.0f;
    sSteps++;
    rvlGatherAround(self->mPosition + self->mHeadVec * 25.0f);
    __real__ZN5Mario6updateEv(self);
    gMarioAsks = false;
#ifdef COLLISION_CHECK
    static u32 steps;
    if (++steps % 256 == 0) {
        for (u32 i = 0; i < ARRAY_SIZE(gMarioShort); i++) {
            hostLog("mario: check %lu, %lu short, %lu long", i, gMarioShort[i], gMarioLong[i]);
        }
    }
#endif
}

void __real__ZN5Mario22recordRelativePositionEv(Mario*);
void __wrap__ZN5Mario22recordRelativePositionEv(Mario* self) {
    // It passes over every triangle of a piece that did not move.
    gMarioAsks = true;
#ifdef COLLISION_CHECK
    checkBoth(
        self, 7, "record",
        [&] {
            gMovedPartsOnly = true;
            __real__ZN5Mario22recordRelativePositionEv(self);
            gMovedPartsOnly = false;
        },
        [&] { __real__ZN5Mario22recordRelativePositionEv(self); });
#else
    gMovedPartsOnly = true;
    __real__ZN5Mario22recordRelativePositionEv(self);
    gMovedPartsOnly = false;
#endif
    gMarioAsks = false;
}

}  // extern "C"

// ##############################################################################################
// # Mario's skeleton in the steps nobody sees                                                  #
// #                                                                                            #
// # Mario's 30 joints were mixed from up to 4 animations at every step, also in the 1 to 3 of  #
// # 4 that are not drawn. His hit sensors and effects follow the joints, so they still have to #
// # move with him (8 Nov: a spin's trail was a zig-zag). In a step that is not drawn he keeps  #
// # his pose and the whole skeleton is moved as he moved and turned. A spin, a change of       #
// # animation, a mix that grows step by step and anything he does with his arms are calculated #
// # as before, and so is every step that is drawn.                                             #
// ##############################################################################################
extern bool gRvl3DSSkipJointCalc;  // LiveActor.cpp: this step is not drawn
extern bool gMarioSkinPending3DS;  // MarioAnimator.cpp: the skin is not of this pose

static struct {
    const J3DModel* model;  // whose joints were calculated last
    Mtx base;               // where he was then
    s32 mixing;             // steps left of a mix of single joints
} sPose;

static bool canKeepPose(const MarioAnimator* self, const J3DModel* pModel) {
    const MarioActor* const actor = self->mActor;
    const XanimeCore* const core = self->mXanimePlayer->mCore;
    return sPose.model == pModel && sPose.mixing <= 0 && !self->_6C && core->_28 == 0 &&
           core->_29 == 0 && core->_20 == 1.0f && actor->mPlayerMode == PlayerMode_Normal &&
           !actor->_482 && !actor->_483 && actor->_3D8 == 0 && !actor->isPunching();
}

static void moveSkeleton(J3DModel* pModel) {
    const MtxPtr now = pModel->getBaseTRMtx();
    const u32 joints = pModel->getModelData()->getJointNum();
    bool turned = false;
    for (u32 i = 0; i < 3; i++) {
        turned |= memcmp(now[i], sPose.base[i], 3 * sizeof(f32)) != 0;
    }
    if (turned) {
        Mtx move;
        PSMTXInverse(sPose.base, move);
        PSMTXConcat(now, move, move);
        for (u32 i = 0; i < joints; i++) {
            PSMTXConcat(move, pModel->getAnmMtx(i), pModel->getAnmMtx(i));
        }
    } else {
        const f32 x = now[0][3] - sPose.base[0][3], y = now[1][3] - sPose.base[1][3],
                  z = now[2][3] - sPose.base[2][3];
        for (u32 i = 0; i < joints; i++) {
            const MtxPtr joint = pModel->getAnmMtx(i);
            joint[0][3] += x;
            joint[1][3] += y;
            joint[2][3] += z;
        }
    }
    PSMTXCopy(now, sPose.base);
}

extern "C" {

// Test: a frame not taken by a step (XanimePlayer::_88) would be shown again in the next one.
static void checkFrameTaken(const MarioAnimator* self) {
#ifdef COLLISION_CHECK
    static u32 steps;
    if (self->mXanimePlayer->_88) {
        hostFatal("mario: the animation stands still");
    }
    if (++steps % 256 == 0) {
        hostLog("mario: %lu poses kept, animation goes on", steps);
    }
#endif
}

void __real__ZN13MarioAnimator4calcEv(MarioAnimator*);
void __wrap__ZN13MarioAnimator4calcEv(MarioAnimator* self) {
    J3DModel* const model = MR::getJ3DModel(self->mActor);
    if (gRvl3DSSkipJointCalc && canKeepPose(self, model)) {
        // The animation's time still passes: updateAfterMovement only takes the next frame after
        // calcAnm took this one (0.25.74 left it out and Mario moved in slow motion).
        self->mXanimePlayer->calcAnm(0);
        self->mXanimePlayer->clearAnm(0);
        checkFrameTaken(self);
        moveSkeleton(model);
        gMarioSkinPending3DS = hostLowMemory();
        return;
    }
    __real__ZN13MarioAnimator4calcEv(self);
    sPose.model = model;
    sPose.mixing--;
    PSMTXCopy(model->getBaseTRMtx(), sPose.base);
}

void __real__ZN10XanimeCore10freezeCopyEP12J3DModelDataPS_mm(XanimeCore*, J3DModelData*,
                                                              XanimeCore*, u32, u32);
void __wrap__ZN10XanimeCore10freezeCopyEP12J3DModelDataPS_mm(XanimeCore* self,
                                                             J3DModelData* pModelData,
                                                             XanimeCore* pOther, u32 joint,
                                                             u32 duration) {
    __real__ZN10XanimeCore10freezeCopyEP12J3DModelDataPS_mm(self, pModelData, pOther, joint,
                                                            duration);
    sPose.mixing = duration + 2;
}

}  // extern "C"
