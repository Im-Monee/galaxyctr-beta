// ##############################################################################################
// # Searches the game repeats at every step                                                    #
// #                                                                                            #
// # The game asks the same things again and again, and each time it reads whole lists of       #
// # names: the number of a sound, whether an animation is on, the areas of a kind, the effects #
// # of an animation. A sound along a rail also tries every 100 units of all of it. On an ARM11 #
// # with 16 KB of cache such lists push out everything else. The linker puts the functions     #
// # below in the place of the game's (tools/3ds/configure.py, "rule link"). They give the same #
// # answer with less reading. Test: tools/3ds/tests/game, and the hashes of tests/world.       #
// ##############################################################################################
#define private public  // the lists of AreaObjContainer and PlanetGravityManager
#include "Game/AreaObj/AreaObjContainer.hpp"
#include "Game/Gravity/PlanetGravityManager.hpp"
#include "Game/NameObj/NameObjExecuteHolder.hpp"
#undef private
#include "Game/Animation/XanimePlayer.hpp"
#include "Game/Animation/XanimeResource.hpp"
#include "Game/AreaObj/AreaForm.hpp"
#include "Game/AreaObj/AreaObj.hpp"
#include "Game/Util/AreaObjUtil.hpp"
#include "Game/AudioLib/AudSoundNameConverter.hpp"
#include "Game/Effect/AutoEffectInfo.hpp"
#include "Game/Effect/MultiEmitter.hpp"
#include "Game/Effect/SingleEmitter.hpp"
#include "Game/Effect/SyncBckEffectChecker.hpp"
#include "Game/Effect/SyncBckEffectInfo.hpp"
#include "Game/Gravity.hpp"
#include "Game/LiveActor/ActorAnimKeeper.hpp"
#include "Game/LiveActor/EffectKeeper.hpp"
#include "Game/Map/BezierRail.hpp"
#include "Game/MapObj/StageEffectDataTable.hpp"
#include "Game/Scene/SceneObjHolder.hpp"
#include "Game/Screen/LayoutActor.hpp"
#include "Game/Screen/LayoutCoreUtil.hpp"
#include "Game/System/ResourceHolder.hpp"
#include "Game/System/ResourceInfo.hpp"
#include "Game/Util/LiveActorUtil.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/PlayerUtil.hpp"
#include "Game/Util/SoundUtil.hpp"
#include "Game/Util/StringUtil.hpp"
#include <JSystem/JGadget/hashcode.hpp>
#include <JSystem/JParticle/JPAResource.hpp>
#include <JSystem/JParticle/JPAResourceManager.hpp>
#include <JSystem/JUtility/JUTNameTab.hpp>
#include <cstring>

// ##############################################################################################
// # What the answers below are kept by                                                         #
// #                                                                                            #
// # A name written in the program never changes, so its address says which one it is.          #
// ##############################################################################################
extern "C" const char __exidx_start[];  // where the program's constant data ends
static inline bool isWrittenInProgram(const char* pName) {
    return pName < __exidx_start;
}

// Goes up when a table of resources or the animations of an effect change.
static u32 sChanges;
// Goes up when an effect takes another name, as those of the kind of ground do in play. Only the
// answers about effects look at it. Both numbers only grow, so their sum never comes back.
static u32 sEffectNames;
static inline u32 effectChanges() { return sChanges + sEffectNames; }

// An answer can be in 8 places in a row, the first one given by an address. This returns the one
// that has it, or else the one to write: an old one if there is. With 4 places and 256 in the
// table some of Mario's animations had no room and were searched for again at every step.
template < typename T, u32 N, typename Same >
static inline T& placeFor(T (&places)[N], uintptr_t address, Same same) {
    const u32 first = static_cast< u32 >(address) * 2654435769u >> 16;
    T* free = nullptr;
    for (u32 i = 0; i < 8; i++) {
        T& place = places[(first + i) % N];
        if (same(place)) {
            return place;
        }
        if (free == nullptr && place.isOld()) {
            free = &place;
        }
    }
    return free != nullptr ? *free : places[first % N];
}

// ##############################################################################################
// # The number of a sound from its name                                                        #
// #                                                                                            #
// # The place in the game's table of the last sounds asked for. The name is compared again, so #
// # a place taken by another sound only sends the question back to the game's search.          #
// ##############################################################################################
static u16 sLastFound[256];

extern "C" {

JAISoundID __real__ZNK21AudSoundNameConverter10getSoundIDEPKcm(const AudSoundNameConverter*,
                                                                const char*, u32);
JAISoundID __wrap__ZNK21AudSoundNameConverter10getSoundIDEPKcm(
    const AudSoundNameConverter* self, const char* pName, u32 hash) {
    u16& place = sLastFound[hash % 256];
    if (place < self->mNumItems) {
        const AudSoundNameData& data = self->mSoundNameData[place];
        if (data.mHash == hash && strcmp(data.mName, pName) == 0) {
            return data.mID;
        }
    }
    const JAISoundID id = __real__ZNK21AudSoundNameConverter10getSoundIDEPKcm(self, pName, hash);
    if (!id.isAnonymous()) {
        // The groups of the 3 sections, as in getSoundNameTableNumItem_inSection.
        static const u8 kFirstGroup[3] = {0, 14, 16};
        place = self->mGroupItemOffsets[kFirstGroup[id.getSectionID()] + id.getGroupID()] +
                id.getWaveID();
    }
    return id;
}

JAISoundID __wrap__ZNK21AudSoundNameConverter10getSoundIDEPKc(const AudSoundNameConverter* self,
                                                               const char* pName) {
    return __wrap__ZNK21AudSoundNameConverter10getSoundIDEPKcm(self, pName,
                                                               JGadget::getHashCode(pName));
}

}  // extern "C"

// ##############################################################################################
// # The nearest point of a rail                                                                #
// #                                                                                            #
// # Each part of a rail is a curve inside the box around its 4 control points. The part with   #
// # the nearest box goes first, then only the ones whose box is nearer than the point found.   #
// ##############################################################################################
// No point of the part is nearer than this (squared). The 4 units are for the rounding.
static f32 boxDistance(const RailPart& part, const TVec3f& rPos) {
    const f32* start;
    const f32* degree[3];  // pos(t) = start + 3t * [0] + 3t2 * [1] + t3 * [2]
    if (part.mRailPartLinear != nullptr) {
        start = &part.mRailPartLinear->mStart.x;
        degree[0] = &part.mRailPartLinear->mCtrlDegree1.x;
    } else {
        start = &part.mRailPartBezier->mStart.x;
        degree[0] = &part.mRailPartBezier->mCtrlDegree1.x;
        degree[1] = &part.mRailPartBezier->mCtrlDegree2.x;
        degree[2] = &part.mRailPartBezier->mCtrlDegree3.x;
    }
    f32 sum = 0.0f;
    for (int axis = 0; axis < 3; axis++) {
        const f32 from = start[axis] - (&rPos.x)[axis];
        f32 low = from, high = from;
        const f32 a = degree[0][axis];
        f32 corners[3] = {from + a, from, from};
        if (part.mRailPartLinear == nullptr) {
            const f32 b = degree[1][axis];
            corners[1] = from + 2.0f * a + b;
            corners[2] = from + 3.0f * (a + b) + degree[2][axis];
        }
        for (f32 corner : corners) {
            low = corner < low ? corner : low;
            high = corner > high ? corner : high;
        }
        const f32 gap = (low > -high ? low : -high) - 4.0f;
        if (gap > 0.0f) {
            sum += gap * gap;
        }
    }
    return sum;
}

// The game's search in 1 part: the parameter of the nearest point and its squared distance.
static f32 nearestInPart(const RailPart& part, const TVec3f& rPos, f32* pParam) {
    TVec3f pos;
    *pParam = part.getNearestParam(rPos, 100.0f / part.getTotalLength());
    part.calcPos(&pos, *pParam);
    pos.sub(rPos);
    return pos.squared();
}

extern "C" f32 __wrap__ZNK10BezierRail22getNearestRailPosCoordERKN9JGeometry5TVec3IfEE(
    const BezierRail* self, const TVec3f& rPos) {
    int first = 0;
    f32 firstBox = FLOAT_MAX;
    for (int i = 0; i < self->mNumRailParts && self->mNumRailParts > 1; i++) {
        const f32 box = boxDistance(self->mRailParts[i], rPos);
        if (box < firstBox) {
            firstBox = box;
            first = i;
        }
    }
    int best = first;
    f32 bestParam;
    f32 bestDistance = nearestInPart(self->mRailParts[first], rPos, &bestParam);
    for (int i = 0; i < self->mNumRailParts; i++) {
        if (i == first || boxDistance(self->mRailParts[i], rPos) > bestDistance) {
            continue;
        }
        f32 param;
        const f32 distance = nearestInPart(self->mRailParts[i], rPos, &param);
        // Of 2 parts at the same distance the game takes the earlier one.
        if (distance < bestDistance || (distance == bestDistance && i < best)) {
            best = i;
            bestParam = param;
            bestDistance = distance;
        }
    }
    const f32 start = best == 0 ? 0.0f : self->mPointCoords[best - 1];
    return start + self->mRailParts[best].getLength(0.0f, bestParam, 10);
}

// ##############################################################################################
// # The electric rails' point nearest to Mario                                                 #
// #                                                                                            #
// # An electric rail stays where it is and asks at every step for its point nearest to Mario,  #
// # where its 30 unit sensor and its sound are. From D units away Mario has to move D before   #
// # he touches it. Until he has moved a 10th of that the answer is kept, and never within      #
// # RAIL_NEAR of the rail: the shock comes at the same step as ever.                           #
// ##############################################################################################
static const f32 RAIL_NEAR = 500.0f;

static struct NearRail {
    const LiveActor* rail;
    TVec3f place;     // the rail's own, for another rail at the same address
    TVec3f from, to;  // Mario's place at the last search, and its answer
    f32 coord, free2;  // free2: how far Mario may go from there, squared
} sNearRails[32];

extern "C" void* _ZTV12ElectricRail[];

extern "C" f32 __real__ZN2MR18calcNearestRailPosEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_(
    TVec3f*, const LiveActor*, const TVec3f&);

extern "C" f32 __wrap__ZN2MR18calcNearestRailPosEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_(
    TVec3f* pOut, const LiveActor* actor, const TVec3f& rPos) {
    if (*reinterpret_cast< void** const* >(actor) != &_ZTV12ElectricRail[2] ||
        &rPos != MR::getPlayerCenterPos()) {
        return __real__ZN2MR18calcNearestRailPosEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_(
            pOut, actor, rPos);
    }
    NearRail& near = sNearRails[(reinterpret_cast< u32 >(actor) * 2654435761u) >> 27];
    if (near.rail != actor || !(near.from.squared(rPos) < near.free2) ||
        near.place.squared(actor->mPosition) != 0.0f) {
        near.rail = actor;
        near.place.set(actor->mPosition);
        near.from.set(rPos);
        near.coord = __real__ZN2MR18calcNearestRailPosEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_(
            &near.to, actor, rPos);
        const f32 distance = near.to.distance(rPos);
        near.free2 = distance > RAIL_NEAR ? distance * distance * 0.01f : 0.0f;
    }
    pOut->set(near.to);
    return near.coord;
}

// ##############################################################################################
// # An animation from its name                                                                 #
// #                                                                                            #
// # Mario asks about 60 times a step whether an animation is on. Most of the names are not in  #
// # the table of his 700 files, and each question read all of it.                              #
// ##############################################################################################
static struct Motion {
    const char* name;
    const ResFileInfo* files;
    const XanimeSwapTable* swaps;
    u32 changes;
    void* motion;
    uintptr_t check;  // the others together: wrong if 2 threads wrote here at the same time

    bool isOld() const { return changes != sChanges; }
    uintptr_t together() const {
        return reinterpret_cast< uintptr_t >(name) ^ reinterpret_cast< uintptr_t >(files) ^
               reinterpret_cast< uintptr_t >(swaps) ^ reinterpret_cast< uintptr_t >(motion) ^
               ~changes;
    }
} sMotions[512];

extern "C" {

void* __real__ZNK19XanimeResourceTable13findResMotionEPKc(const XanimeResourceTable*,
                                                          const char*);
void* __wrap__ZNK19XanimeResourceTable13findResMotionEPKc(const XanimeResourceTable* self,
                                                          const char* pName) {
    if (!isWrittenInProgram(pName)) {
        return __real__ZNK19XanimeResourceTable13findResMotionEPKc(self, pName);
    }
    const ResFileInfo* files = self->mResourceHolder->mMotionResTable->mFileInfoTable;
    const uintptr_t address =
        reinterpret_cast< uintptr_t >(pName) + (reinterpret_cast< uintptr_t >(files) >> 5);
    Motion& place = placeFor(sMotions, address, [=](const Motion& motion) {
        return motion.name == pName && motion.files == files && motion.swaps == self->mSwapTable;
    });
    const Motion kept = place;
    if (kept.name == pName && kept.files == files && kept.swaps == self->mSwapTable &&
        kept.changes == sChanges && kept.check == kept.together()) {
        return kept.motion;
    }
    Motion found = {pName, files, self->mSwapTable, sChanges,
                    __real__ZNK19XanimeResourceTable13findResMotionEPKc(self, pName), 0};
    found.check = found.together();
    place = found;
    return found.motion;
}

ResFileInfo* __real__ZN8ResTable3addEPKcPvb(ResTable*, const char*, void*, bool);
ResFileInfo* __wrap__ZN8ResTable3addEPKcPvb(ResTable* self, const char* pName, void* pResource,
                                            bool stripExt) {
    ResFileInfo* info = __real__ZN8ResTable3addEPKcPvb(self, pName, pResource, stripExt);
    sChanges++;
    return info;
}

void __real__ZN8ResTable16newFileInfoTableEm(ResTable*, u32);
void __wrap__ZN8ResTable16newFileInfoTableEm(ResTable* self, u32 count) {
    __real__ZN8ResTable16newFileInfoTableEm(self, count);
    sChanges++;
}

}  // extern "C"

// ##############################################################################################
// # The group of an animation from its name                                                    #
// #                                                                                            #
// # Near other characters Mario asks about 290 times a step whether one of his groups of       #
// # animations is on, and each time the name was read whole and searched for again. His table  #
// # and the one of his ghost are lists of the program that never change, so an answer is good  #
// # for ever: it is kept by the addresses of the list and of the name.                         #
// ##############################################################################################
static struct Group {
    const char* name;
    const XanimeGroupInfo* list;
    const XanimeGroupInfo* found;
    uintptr_t check;  // the others together, as in Motion

    uintptr_t together() const {
        return ~(reinterpret_cast< uintptr_t >(name) ^ reinterpret_cast< uintptr_t >(list) ^
                 reinterpret_cast< uintptr_t >(found));
    }
} sGroups[512];

extern "C" {

const XanimeGroupInfo*
__real__ZNK19XanimeResourceTable12getGroupInfoEPKc(const XanimeResourceTable*, const char*);
const XanimeGroupInfo*
__wrap__ZNK19XanimeResourceTable12getGroupInfoEPKc(const XanimeResourceTable* self,
                                                   const char* pName) {
    const XanimeGroupInfo* list = self->mGroupInfos;
    Group& place = sGroups[static_cast< u32 >(reinterpret_cast< uintptr_t >(pName)) *
                               2654435769u >> 23];
    const Group kept = place;
    if (kept.name == pName && kept.list == list && kept.check == kept.together()) {
        return kept.found;
    }
    Group group = {pName, list,
                   __real__ZNK19XanimeResourceTable12getGroupInfoEPKc(self, pName), 0};
    if (self->_0 == 1 && isWrittenInProgram(pName)) {
        group.check = group.together();
        place = group;
    }
    return group.found;
}

}  // extern "C"

// ##############################################################################################
// # Whether an actor plays an action                                                           #
// #                                                                                            #
// # A Toad asks at every step whether it plays its action before it starts it. The name of the #
// # action gives that of the animation, after a search among all of the actor's actions, which #
// # are the same from its birth on.                                                            #
// ##############################################################################################
static struct Action {
    const char* name;
    const ActorAnimKeeperInfo* actions;
    const char* animation;
    u32 changes;
    uintptr_t check;  // the others together, as in Motion

    bool isOld() const { return changes != sChanges; }
    uintptr_t together() const {
        return reinterpret_cast< uintptr_t >(name) ^ reinterpret_cast< uintptr_t >(actions) ^
               reinterpret_cast< uintptr_t >(animation) ^ ~changes;
    }
} sActions[128];

extern "C" {

bool __wrap__ZNK15ActorAnimKeeper9isPlayingEPKc(const ActorAnimKeeper* self, const char* pName) {
    const ActorAnimKeeperInfo* const actions = self->mInfoArray;
    const uintptr_t address =
        reinterpret_cast< uintptr_t >(pName) + (reinterpret_cast< uintptr_t >(actions) >> 3);
    Action& place = placeFor(sActions, address, [=](const Action& action) {
        return action.name == pName && action.actions == actions;
    });
    const Action kept = place;
    if (kept.name == pName && kept.actions == actions && kept.changes == sChanges &&
        kept.check == kept.together()) {
        return MR::isBckPlaying(self->mActor, kept.animation);
    }
    const ActorAnimKeeperInfo* const action = self->findAnimInfo(pName);
    const char* animation = action == nullptr             ? pName :
                            action->mBckInfo.mName != nullptr ? action->mBckInfo.mName :
                                                                action->mName;
    if (isWrittenInProgram(pName)) {
        Action found = {pName, actions, animation, sChanges, 0};
        found.check = found.together();
        place = found;
    }
    return MR::isBckPlaying(self->mActor, animation);
}

}  // extern "C"

// ##############################################################################################
// # The numbers of the counters                                                                #
// #                                                                                            #
// # The counters of coins, star bits and lives write their number at every step. It becomes a  #
// # text, and the panes for it are looked for by name in the whole layout, once for each text  #
// # they hold. The same number on the same pane has nothing to change, unless somebody else    #
// # wrote a text meanwhile.                                                                    #
// ##############################################################################################
static struct Number {
    const LayoutActor* layout;
    const char* pane;
    s32 number;
    u32 changes, texts;

    bool isOld() const { return changes != sChanges; }
} sNumbers[16];
static u32 sTexts;  // written by others
static bool sWritesNumber;

extern "C" {

void __real__ZN2MR25setTextBoxNumberRecursiveEP11LayoutActorPKcl(LayoutActor*, const char*, s32);
void __wrap__ZN2MR25setTextBoxNumberRecursiveEP11LayoutActorPKcl(LayoutActor* pActor,
                                                                 const char* pPaneName,
                                                                 s32 number) {
    if (!isWrittenInProgram(pPaneName)) {
        __real__ZN2MR25setTextBoxNumberRecursiveEP11LayoutActorPKcl(pActor, pPaneName, number);
        return;
    }
    Number& place = placeFor(sNumbers, reinterpret_cast< uintptr_t >(pActor),
                             [=](const Number& n) {
                                 return n.layout == pActor && n.pane == pPaneName;
                             });
    const Number now = {pActor, pPaneName, number, sChanges, sTexts};
    if (memcmp(&place, &now, sizeof(now)) != 0) {
        sWritesNumber = true;
        __real__ZN2MR25setTextBoxNumberRecursiveEP11LayoutActorPKcl(pActor, pPaneName, number);
        sWritesNumber = false;
        place = now;
    }
}

u16 __real__ZN14LayoutCoreUtil17setTextBoxMessageEPN4nw4r3lyt7TextBoxEPKw(nw4r::lyt::TextBox*,
                                                                          const wchar_t*);
u16 __wrap__ZN14LayoutCoreUtil17setTextBoxMessageEPN4nw4r3lyt7TextBoxEPKw(
    nw4r::lyt::TextBox* pTextBox, const wchar_t* pMessage) {
    sTexts += !sWritesNumber;
    return __real__ZN14LayoutCoreUtil17setTextBoxMessageEPN4nw4r3lyt7TextBoxEPKw(pTextBox,
                                                                                 pMessage);
}

}  // extern "C"

// ##############################################################################################
// # The number of a joint or of a material from its name                                       #
// #                                                                                            #
// # The game asks for Mario's joints by name, 23 times a loop, and whether a model has the one #
// # called "MarioPosition". The answers are kept for the names written in the program, until   #
// # another table of names is made or changed: a new one may be where an old one was.          #
// ##############################################################################################
static u32 sNameTables = 1;
static struct NamePlace {
    const JUTNameTab* table;
    const char* name;
    u32 tables;
    s32 index;
} sNamePlaces[128];

extern "C" {

s32 __real__ZNK10JUTNameTab8getIndexEPKc(const JUTNameTab*, const char*);
s32 __wrap__ZNK10JUTNameTab8getIndexEPKc(const JUTNameTab* self, const char* pName) {
    if (!isWrittenInProgram(pName)) {
        return __real__ZNK10JUTNameTab8getIndexEPKc(self, pName);
    }
    const u32 key =
        reinterpret_cast< uintptr_t >(self) / 4 + reinterpret_cast< uintptr_t >(pName);
    NamePlace& place = sNamePlaces[key * 2654435769u >> 25];
    if (place.table != self || place.name != pName || place.tables != sNameTables) {
        place = {self, pName, sNameTables, __real__ZNK10JUTNameTab8getIndexEPKc(self, pName)};
    }
    return place.index;
}

void __real__ZN10JUTNameTabC1EPK7ResNTAB(JUTNameTab*, const ResNTAB*);
void __wrap__ZN10JUTNameTabC1EPK7ResNTAB(JUTNameTab* self, const ResNTAB* pNameTable) {
    sNameTables++;
    __real__ZN10JUTNameTabC1EPK7ResNTAB(self, pNameTable);
}

void __real__ZN10JUTNameTab11setResourceEPK7ResNTAB(JUTNameTab*, const ResNTAB*);
void __wrap__ZN10JUTNameTab11setResourceEPK7ResNTAB(JUTNameTab* self,
                                                   const ResNTAB* pNameTable) {
    sNameTables++;
    __real__ZN10JUTNameTab11setResourceEPK7ResNTAB(self, pNameTable);
}

}  // extern "C"

// ##############################################################################################
// # The areas of a kind                                                                        #
// #                                                                                            #
// # The game looks for the name in those of 67 kinds, which it always makes in the same order. #
// # So the place of a kind is found only once. Each word is the address of the name x 128 plus #
// # the place: the program is smaller than the 32 MB this has room for. There are about 80     #
// # names, so the words never all get used.                                                    #
// ##############################################################################################
static u32 sAreaKinds[256];

extern "C" {

AreaObjMgr* __real__ZNK16AreaObjContainer10getManagerEPKc(const AreaObjContainer*, const char*);
AreaObjMgr* __wrap__ZNK16AreaObjContainer10getManagerEPKc(const AreaObjContainer* self,
                                                          const char* pName) {
    if (!isWrittenInProgram(pName)) {
        return __real__ZNK16AreaObjContainer10getManagerEPKc(self, pName);
    }
    const u32 name = static_cast< u32 >(reinterpret_cast< uintptr_t >(pName)) * 128;
    u32* place = &sAreaKinds[name * 2654435769u >> 24];
    while (*place != 0) {
        const u32 kept = *place - name;
        if (kept < self->mNumManagers) {
            return self->mManagerArray[kept];
        }
        place = place == &sAreaKinds[255] ? sAreaKinds : place + 1;
    }
    AreaObjMgr* manager = __real__ZNK16AreaObjContainer10getManagerEPKc(self, pName);
    for (u32 i = 0; i < self->mNumManagers; i++) {
        if (self->mManagerArray[i] == manager) {
            *place = name + i;
        }
    }
    return manager;
}

}  // extern "C"

// ##############################################################################################
// # The sound of an object that moves                                                          #
// #                                                                                            #
// # Every object of the map compares its name with up to 150 at each step. The answer depends  #
// # only on the text, so it is kept with a copy of it. Only the main thread moves objects.     #
// ##############################################################################################
struct Moving {
    const char* sound;
    bool hasEffects;
};
static struct MovingPlace {
    char name[32];
    Moving moving;

    bool isOld() const { return name[0] == '\0'; }
} sMoving[64];

extern "C" const char* __real__ZN2MR11StageEffect11getMovingSeEPKc(const char*);

static Moving movingOf(const char* pName) {
    const auto same = [=](const MovingPlace& place) { return strcmp(place.name, pName) == 0; };
    MovingPlace& place = placeFor(sMoving, reinterpret_cast< uintptr_t >(pName), same);
    if (same(place)) {
        return place.moving;
    }
    const Moving moving = {__real__ZN2MR11StageEffect11getMovingSeEPKc(pName),
                           MR::StageEffect::isExistStageEffectData(pName)};
    const size_t size = strlen(pName) + 1;
    if (size <= sizeof(place.name)) {
        memcpy(place.name, pName, size);
        place.moving = moving;
    }
    return moving;
}

extern "C" {

const char* __wrap__ZN2MR11StageEffect11getMovingSeEPKc(const char* pName) {
    return movingOf(pName).sound;
}

bool __wrap__ZN2MR11StageEffect20tryStageEffectMovingEP9LiveActorPKc(LiveActor* pActor,
                                                                     const char* pName) {
    const Moving moving = movingOf(pName);
    if (!moving.hasEffects) {
        return false;
    }
    if (moving.sound != nullptr) {
        MR::startLevelSound(pActor, moving.sound);
    }
    MR::StageEffect::rumblePadMoving(pActor, pName);
    return true;
}

}  // extern "C"

// ##############################################################################################
// # The effects of an animation                                                                #
// #                                                                                            #
// # At every step each effect of an actor compares the name of the animation with its own.     #
// # While the animation stays the same, only the effects that have it, or that wait for its    #
// # end, have something to do. They are kept as 1 bit each: up to 14 of the 307 of Mario. An   #
// # effect that lives until another animation begins (mContinueAnimEnd) and that is not of     #
// # this one is deleted at every step, 5 for each Toad: a second bit says it, and its names    #
// # are not compared any more. A third bit is for those that have the animation: only its      #
// # frame is left to look at. A fourth is for those of the kind of ground ("Attr" in their     #
// # name), whose name changes with it. When a step found nothing alive to delete, the next     #
// # ones have nothing to delete until an effect begins anywhere (sLinks).                      #
// ##############################################################################################
static u32 sLinks = 1;

static struct alignas(32) EffectsOn {
    const EffectKeeper* keeper;
    const char* animation;
    u32 changes;
    u32 links;  // sLinks when nothing was left to delete
    struct {
        u32 all, deleted, ofAnimation;
    } bits[10];

    bool isOld() const { return changes != effectChanges(); }
} sEffectsOn[128];

static bool hasAlive(const MultiEmitter* emitter) {
    for (s32 i = 0; i < emitter->mEmitters.size(); i++) {
        if (emitter->mEmitters[i].isValid()) {
            return true;
        }
    }
    return emitter->mChildren.size() != 0;
}

// EffectKeeper::syncEffectBck, for an effect known to have the animation.
static void syncEffectOn(const SyncBckEffectChecker* checker, MultiEmitter* emitter) {
    const SyncBckEffectInfo* const info = emitter->_24;
    const f32 frame = info->mStartFrame;
    const J3DFrameCtrl* const ctrl = checker->mPlayer->getFrameCtrl();
    if ((checker->mIsReset && 0.0f != ctrl->getRate() &&
         MR::isNearZero(frame + ctrl->getRate() - ctrl->getFrame())) ||
        checker->checkPass(frame)) {
        emitter->createOneTimeEmitter();
    }
    emitter->createForeverEmitter();
    if (0.0f <= info->mEndFrame && checker->checkPass(info->mEndFrame)) {
        emitter->deleteEmitter();
    }
}

extern "C" {

void __real__ZN13SingleEmitter4linkEP15ParticleEmitter(SingleEmitter*, ParticleEmitter*);
void __wrap__ZN13SingleEmitter4linkEP15ParticleEmitter(SingleEmitter* self,
                                                       ParticleEmitter* pEmitter) {
    sLinks++;
    __real__ZN13SingleEmitter4linkEP15ParticleEmitter(self, pEmitter);
}

void __real__ZN12MultiEmitter7setNameEPKc(MultiEmitter*, const char*);
void __wrap__ZN12MultiEmitter7setNameEPKc(MultiEmitter* self, const char* pName) {
    __real__ZN12MultiEmitter7setNameEPKc(self, pName);
    sEffectNames++;
}

void __wrap__ZN12EffectKeeper6updateEv(EffectKeeper* self) {
    SyncBckEffectChecker* checker = self->_20;
    if (checker == nullptr) {
        self->updateAttributeEffect();
        return;
    }
    checker->updateBefore();
    const char* animation = checker->mCurrentBckName;
    const u32 count = self->_C.size();
    EffectsOn& place =
        placeFor(sEffectsOn, reinterpret_cast< uintptr_t >(self),
                 [=](const EffectsOn& effects) { return effects.keeper == self; });
    const bool kept =
        place.keeper == self && place.animation == animation && place.changes == effectChanges();
    if (kept && animation == checker->mPrevBckName) {
        const bool deletes = place.links != sLinks;
        const u32 links = sLinks;
        bool isAlive = false;
        for (u32 i = 0; i < count; i += 32) {
            const u32 deleted = place.bits[i / 32].deleted;
            const u32 ofAnimation = place.bits[i / 32].ofAnimation;
            u32 bits = place.bits[i / 32].all & ~(deletes ? 0 : deleted);
            for (; bits != 0; bits &= bits - 1) {
                MultiEmitter* const emitter = self->_C[i + __builtin_ctz(bits)];
                const u32 bit = bits & -bits;
                if (deleted & bit) {
                    if (hasAlive(emitter)) {
                        isAlive = true;
                        emitter->deleteEmitter();
                    }
                } else if (ofAnimation & bit) {
                    syncEffectOn(checker, emitter);
                } else {
                    self->syncEffectBck(emitter);
                }
            }
        }
        if (deletes && !isAlive) {
            place.links = links;
        }
    } else {
        __typeof__(place.bits) bits = {};
        // As in SyncBckEffectChecker::isDelete and XanimePlayer::isTerminate.
        const XanimePlayer* const player = checker->mPlayer;
        const bool isAlone = animation != nullptr && player->mCurrentAnimation != nullptr &&
                             player->mResourceTable->getGroupInfo(animation) == nullptr;
        for (u32 i = 0; i < count; i++) {
            MultiEmitter* emitter = self->_C[i];
            const SyncBckEffectInfo* info = emitter->_24;
            self->syncEffectBck(emitter);
            if (info != nullptr && i < 32 * ARRAY_SIZE(bits)) {
                const bool isOn = info->isRegisteredBck(animation);
                const u32 all = isOn || info->mContinueAnimEnd;
                const u32 deleted = !isOn && info->mContinueAnimEnd && isAlone;
                bits[i / 32].all |= all << i % 32;
                bits[i / 32].deleted |= deleted << i % 32;
                const u32 isPlain =
                    isOn && !MR::isEqualSubString(emitter->_28->getName(), "Attr");
                bits[i / 32].ofAnimation |= isPlain << i % 32;
            }
        }
        if (count <= 32 * ARRAY_SIZE(bits)) {
            place.keeper = self;
            place.animation = animation;
            place.changes = effectChanges();
            place.links = 0;
            memcpy(place.bits, bits, sizeof(bits));
        }
    }
    checker->updateAfter();
    self->updateAttributeEffect();
}

void __real__ZN12MultiEmitter11initSyncBckEP12XanimePlayerPKclf(MultiEmitter*, XanimePlayer*,
                                                                const char*, s32, f32);
void __wrap__ZN12MultiEmitter11initSyncBckEP12XanimePlayerPKclf(MultiEmitter* self,
                                                                XanimePlayer* pPlayer,
                                                                const char* pName, s32 capacity,
                                                                f32 startFrame) {
    __real__ZN12MultiEmitter11initSyncBckEP12XanimePlayerPKclf(self, pPlayer, pName, capacity,
                                                               startFrame);
    sChanges++;
}

void __real__ZN12MultiEmitter10addSyncBckEPK12XanimePlayerPKc(MultiEmitter*, const XanimePlayer*,
                                                              const char*);
void __wrap__ZN12MultiEmitter10addSyncBckEPK12XanimePlayerPKc(MultiEmitter* self,
                                                              const XanimePlayer* pPlayer,
                                                              const char* pName) {
    __real__ZN12MultiEmitter10addSyncBckEPK12XanimePlayerPKc(self, pPlayer, pName);
    sChanges++;
}

void __real__ZN12MultiEmitter17setContinueBckEndEb(MultiEmitter*, bool);
void __wrap__ZN12MultiEmitter17setContinueBckEndEb(MultiEmitter* self, bool isContinue) {
    __real__ZN12MultiEmitter17setContinueBckEndEb(self, isContinue);
    sChanges++;
}

}  // extern "C"

// ##############################################################################################
// # Has this object that effect?                                                               #
// #                                                                                            #
// # Every object of the map asks 2 times a loop if it has an effect for when it waits. The     #
// # effects of an object are all registered before it moves, and their number is compared.     #
// ##############################################################################################
static struct {
    const EffectKeeper* keeper;
    const char* name;
    u32 changes;
    u16 count;
    bool answer;
} sHasEffect[64];

extern "C" {

bool __real__ZN2MR18isRegisteredEffectEPK9LiveActorPKc(const LiveActor*, const char*);
bool __wrap__ZN2MR18isRegisteredEffectEPK9LiveActorPKc(const LiveActor* pActor,
                                                       const char* pName) {
    const EffectKeeper* const keeper = pActor->mEffectKeeper;
    // _30: the names change with the ground
    if (keeper == nullptr || pName == nullptr || keeper->_30) {
        return __real__ZN2MR18isRegisteredEffectEPK9LiveActorPKc(pActor, pName);
    }
    const u32 key =
        reinterpret_cast< uintptr_t >(keeper) / 4 + reinterpret_cast< uintptr_t >(pName);
    auto& place = sHasEffect[key * 2654435769u >> 26];
    const u16 count = keeper->_C.size();
    if (place.keeper != keeper || place.name != pName || place.changes != effectChanges() ||
        place.count != count) {
        place = {keeper, pName, effectChanges(), count,
                 __real__ZN2MR18isRegisteredEffectEPK9LiveActorPKc(pActor, pName)};
    }
    return place.answer;
}

}  // extern "C"

// ##############################################################################################
// # What is far from a point                                                                   #
// #                                                                                            #
// # Which way is down, and in which areas is a point: each question went through every planet  #
// # of the galaxy and every area of a kind, whose data are up to 64 KB, 4 times the cache.     #
// # Here each has a sphere that holds all it reaches, 16 bytes, and only the ones whose sphere #
// # has the point are asked. What moves with something else has no sphere and is always asked. #
// # The others never change once they are in their list: a list is read again when it has more #
// # or when the scene is a new one. The spheres are a bit larger, for the rounding.            #
// ##############################################################################################
struct Reach {
    TVec3f center;
    f32 square;  // of the radius

    void set(const TVec3f& rCenter, f32 radius) {
        const f32 larger = radius * 1.001f + 10.0f;
        center = rCenter;
        square = larger * larger;
    }
    void setAll() { square = FLOAT_MAX; }
    f32 squaredTo(const TVec3f& rPos) const {
        const f32 x = rPos.x - center.x, y = rPos.y - center.y, z = rPos.z - center.z;
        return x * x + y * y + z * z;
    }
    bool hasNot(const TVec3f& rPos) const { return squaredTo(rPos) > square; }
    // What is left between the point and the sphere, 1 less for the rounding.
    f32 distance(const TVec3f& rPos) const {
        const f32 left = sqrtf(squaredTo(rPos)) - sqrtf(square) - 1.0f;
        return left > 0.0f ? left : 0.0f;
    }
};

// ##############################################################################################
// # Gravity                                                                                    #
// ##############################################################################################
static Reach sGravityReach[128];
static volatile s32 sGravityCount = -1;  // the spheres are of the first ones of this many
// Around a place that asked: the gravities that reach within 300 units of it. 32 places: in the
// fight with Dino Piranha its tail, Mario and 29 Star Pieces ask from different ones in a loop.
static struct GravityPlace {
    TVec3f center;
    u32 count;  // 0: no place, TOO_MANY: the whole list has to be read
} sGravityPlaces[32] __attribute__((aligned(32)));
static u8 sGravityNumbers[ARRAY_SIZE(sGravityPlaces)][48] __attribute__((aligned(32)));
static u32 sNextGravityPlace;
static volatile bool sGravityPlacesBusy;  // another thread may ask while a scene loads
static const PlanetGravity* sMovingGravities[128];
static u32 sMovingGravityCount;

// The start of the functions of a class, which each of its objects points at.
#define FUNCTIONS_OF(CLASS) _ZTV##CLASS
extern "C" const uintptr_t FUNCTIONS_OF(11CubeGravity)[], FUNCTIONS_OF(11DiskGravity)[],
    FUNCTIONS_OF(12PointGravity)[], FUNCTIONS_OF(14SegmentGravity)[],
    FUNCTIONS_OF(15ParallelGravity)[], FUNCTIONS_OF(16DiskTorusGravity)[];

static void findReach(const PlanetGravity* pGravity, Reach* pReach) {
    pReach->setAll();
    for (u32 i = 0; i < sMovingGravityCount; i++) {
        if (sMovingGravities[i] == pGravity) {
            return;
        }
    }
    const uintptr_t* functions = *reinterpret_cast< const uintptr_t* const* >(pGravity) - 2;
    const f32 range = pGravity->mRange + pGravity->mDistant;
    if (functions == FUNCTIONS_OF(15ParallelGravity)) {
        const ParallelGravity* g = static_cast< const ParallelGravity* >(pGravity);
        TVec3f center;
        if (g->mRangeType == ParallelGravity::RangeType_Box) {
            g->mWorldMtx.getTrans(center);
            pReach->set(center, sqrtf(g->mExtentX + g->mExtentY + g->mExtentZ));
        } else if (g->mRangeType == ParallelGravity::RangeType_Cylinder) {
            const f32 half = 0.5f * g->mCylinderHeight, radius = g->mCylinderRadius;
            center = g->mWorldPlanePosition + g->mWorldPlaneUpVec * half;
            pReach->set(center, sqrtf(half * half + radius * radius));
        } else if (g->mRange >= 0.0f) {
            pReach->set(g->mWorldPlanePosition, g->mRange);
        }
    } else if (pGravity->mRange < 0.0f || range < 0.0f) {
        return;  // no end
    } else if (functions == FUNCTIONS_OF(12PointGravity)) {
        pReach->set(static_cast< const PointGravity* >(pGravity)->mTranslation, range);
    } else if (functions == FUNCTIONS_OF(11CubeGravity)) {
        const CubeGravity* g = static_cast< const CubeGravity* >(pGravity);
        TVec3f center;
        g->mPosition.getTrans(center);
        pReach->set(center,
                    sqrtf(g->lenX * g->lenX + g->lenY * g->lenY + g->lenZ * g->lenZ) + range);
    } else if (functions == FUNCTIONS_OF(11DiskGravity)) {
        const DiskGravity* g = static_cast< const DiskGravity* >(pGravity);
        pReach->set(g->mWorldPosition, g->mWorldRadius + range);
    } else if (functions == FUNCTIONS_OF(16DiskTorusGravity)) {
        const DiskTorusGravity* g = static_cast< const DiskTorusGravity* >(pGravity);
        pReach->set(g->mTranslation, g->mWorldRadius + range);
    } else if (functions == FUNCTIONS_OF(14SegmentGravity)) {
        const SegmentGravity* g = static_cast< const SegmentGravity* >(pGravity);
        if (g->mHemisphereExtension[0] == 0.0f && g->mHemisphereExtension[1] == 0.0f) {
            pReach->set((g->mWorldGravityPoints[0] + g->mWorldGravityPoints[1]) * 0.5f,
                        0.5f * g->mAxisLength + range);
        }
    }
}

extern "C" {

void __real__ZN20PlanetGravityManagerC1EPKc(PlanetGravityManager*, const char*);
void __wrap__ZN20PlanetGravityManagerC1EPKc(PlanetGravityManager* self, const char* pName) {
    __real__ZN20PlanetGravityManagerC1EPKc(self, pName);
    sGravityCount = -1;
    sMovingGravityCount = 0;
}

bool __real__ZN2MR28addBaseMatrixFollowerGravityEP16GlobalGravityObjRK12JMapInfoIter(
    GlobalGravityObj*, const JMapInfoIter&);
bool __wrap__ZN2MR28addBaseMatrixFollowerGravityEP16GlobalGravityObjRK12JMapInfoIter(
    GlobalGravityObj* pGravityObj, const JMapInfoIter& rIter) {
    if (!__real__ZN2MR28addBaseMatrixFollowerGravityEP16GlobalGravityObjRK12JMapInfoIter(
            pGravityObj, rIter)) {
        return false;
    }
    // No more than the 128 gravities the game has room for.
    sMovingGravities[sMovingGravityCount++ % 128] = pGravityObj->getGravity();
    sGravityCount = -1;
    return true;
}

static const u32 TOO_MANY = 255;

// The numbers of the gravities around a place, or null when there are too many.
static const u8* findGravityPlace(const TVec3f& rPos, s32 count, u32* pFound) {
    const f32 WIDE = 300.0f;
    for (const GravityPlace& place : sGravityPlaces) {
        const f32 x = rPos.x - place.center.x, y = rPos.y - place.center.y,
                  z = rPos.z - place.center.z;
        if (place.count != 0 && x * x + y * y + z * z < WIDE * WIDE) {
            *pFound = place.count;
            return place.count != TOO_MANY ? sGravityNumbers[&place - sGravityPlaces] : nullptr;
        }
    }
    if (sGravityPlacesBusy) {
        return nullptr;
    }
    sGravityPlacesBusy = true;
    const u32 next = sNextGravityPlace++ % ARRAY_SIZE(sGravityPlaces);
    GravityPlace& place = sGravityPlaces[next];
    u8(&numbers)[48] = sGravityNumbers[next];
    place.count = 0;
    u32 found = 0;
    for (s32 i = 0; i < count && found <= ARRAY_SIZE(numbers); i++) {
        if (sGravityReach[i].square != FLOAT_MAX &&
            sGravityReach[i].distance(rPos) > WIDE) {
            continue;
        }
        if (found < ARRAY_SIZE(numbers)) {
            numbers[found] = i;
        }
        found++;
    }
    place.center = rPos;
    place.count = found == 0 || found > ARRAY_SIZE(numbers) ? TOO_MANY : found;
    *pFound = place.count;
    sGravityPlacesBusy = false;
    return place.count != TOO_MANY ? numbers : nullptr;
}

#define JOIN(PREFIX, CLASS, REST) PREFIX##CLASS##REST
#define TOTAL_GRAVITY(PREFIX)                                    \
    JOIN(PREFIX, _ZNK20PlanetGravityManager22calcTotalGravityVector, \
         EPN9JGeometry5TVec3IfEEP11GravityInfoRKS2_mm)
bool TOTAL_GRAVITY(__real_)(const PlanetGravityManager*, TVec3f*, GravityInfo*, const TVec3f&,
                            u32, u32);
bool TOTAL_GRAVITY(__wrap_)(const PlanetGravityManager* self, TVec3f* pGravity,
                            GravityInfo* pInfo, const TVec3f& rPos, u32 type, u32 host) {
    const s32 count = self->mNumGravities;
    if (sGravityCount != count) {
        for (s32 i = 0; i < count; i++) {
            findReach(self->mGravities[i], &sGravityReach[i]);
        }
        memset(static_cast< void* >(sGravityPlaces), 0, sizeof(sGravityPlaces));
        sGravityCount = count;
    }
    // The game's own function on a list with the near ones only, in the same order.
    alignas(PlanetGravityManager) u8 bytes[sizeof(PlanetGravityManager)];
    PlanetGravityManager* near = reinterpret_cast< PlanetGravityManager* >(bytes);
    s32 nearCount = 0;
    u32 found = 0;
    if (const u8* numbers = findGravityPlace(rPos, count, &found)) {
        for (u32 i = 0; i < found; i++) {
            const u32 number = numbers[i];
            if (!sGravityReach[number].hasNot(rPos)) {
                near->mGravities[nearCount++] = self->mGravities[number];
            }
        }
    } else {
        for (s32 i = 0; i < count; i++) {
            if (!sGravityReach[i].hasNot(rPos)) {
                near->mGravities[nearCount++] = self->mGravities[i];
            }
        }
    }
    near->mNumGravities = nearCount;
    return TOTAL_GRAVITY(__real_)(near, pGravity, pInfo, rPos, type, host);
}

}  // extern "C"

// ##############################################################################################
// # Areas                                                                                      #
// #                                                                                            #
// # Every kind of area is inside its shape, whatever else it asks. The last one of the list    #
// # that has the point is the answer.                                                          #
// ##############################################################################################
static struct AreaReach {
    Reach reach;
    const AreaObj* area;  // some lists are sorted after they are full
} sAreaReach[512];
static u32 sAreaReachUsed;
static struct AreaList {
    const AreaObjMgr* manager;
    s32 count;
    AreaReach* first;
    Reach clear;  // no area of this kind reaches into it
    // The areas that reach within 300 units of a place, the last first.
    TVec3f place;
    u8 placeState;  // 0: no place, 1: these, 2: too many
    u8 nearCount;
    u8 near[18];
} sAreaLists[128];  // the game has 67 kinds

// Mario asks for 12 kinds of area at every step and is far from nearly all of them: for each
// name, the place without them. While a scene is being made its areas are still to come.
extern bool gMarioAsks;  // collision.cpp
static struct AreaClear {
    const char* name;
    Reach clear;
} sAreaClears[128];

static void findReach(const AreaObj* pArea, Reach* pReach) {
    pReach->setAll();
    if (pArea->getFollowMtx() != nullptr) {
        return;
    }
    if (pArea->mFormType == AreaForm::Type_Cube1 || pArea->mFormType == AreaForm::Type_Cube2) {
        const AreaFormCube* form = pArea->getForm< AreaFormCube >();
        TVec3f center = (form->mBounding.i + form->mBounding.f) * 0.5f;
        form->_48.mult(center, center);
        pReach->set(center, 0.5f * (form->mBounding.f - form->mBounding.i).length());
    } else if (pArea->mFormType == AreaForm::Type_Sphere) {
        const AreaFormSphere* form = pArea->getForm< AreaFormSphere >();
        pReach->set(form->mTranslation, form->mRadius);
    } else if (pArea->mFormType == AreaForm::Type_Bowl) {
        const AreaFormBowl* form = pArea->getForm< AreaFormBowl >();
        pReach->set(form->mTranslation, form->_20);
    } else if (pArea->mFormType == AreaForm::Type_Cylinder) {
        const AreaFormCylinder* form = pArea->getForm< AreaFormCylinder >();
        const f32 half = 0.5f * form->mHeight;
        pReach->set(form->mTranslation + form->mRotation * half,
                    sqrtf(half * half + form->mRadius * form->mRadius));
    }
}

extern "C" {

void __real__ZN16AreaObjContainerC1EPKc(AreaObjContainer*, const char*);
void __wrap__ZN16AreaObjContainerC1EPKc(AreaObjContainer* self, const char* pName) {
    __real__ZN16AreaObjContainerC1EPKc(self, pName);
    memset(sAreaLists, 0, sizeof(sAreaLists));
    memset(static_cast< void* >(sAreaClears), 0, sizeof(sAreaClears));
    sAreaReachUsed = 0;
}

#define FIND_IN(PREFIX) PREFIX##_ZNK10AreaObjMgr7find_inERKN9JGeometry5TVec3IfEE
AreaObj* FIND_IN(__real_)(const AreaObjMgr*, const TVec3f&);
static AreaList& findList(const AreaObjMgr* pManager) {
    u32 place = static_cast< u32 >(reinterpret_cast< uintptr_t >(pManager)) * 2654435769u >> 25;
    while (sAreaLists[place].manager != pManager && sAreaLists[place].manager != nullptr) {
        place = (place + 1) % ARRAY_SIZE(sAreaLists);
    }
    return sAreaLists[place];
}

static __attribute__((noinline)) void listAreas(const AreaObjMgr* pManager, AreaList* pList,
                                                const TVec3f& rPos) {
    pList->place = rPos;
    pList->placeState = 1;
    pList->nearCount = 0;
    for (s32 i = pList->count - 1; i >= 0; i--) {
        AreaReach& known = pList->first[i];
        if (known.area != pManager->mArray.begin()[i]) {
            known.area = pManager->mArray.begin()[i];
            findReach(known.area, &known.reach);
        }
        if (known.reach.distance(rPos) > 300.0f) {
            continue;
        }
        if (pList->nearCount == ARRAY_SIZE(pList->near)) {
            pList->placeState = 2;
            return;
        }
        pList->near[pList->nearCount++] = i;
    }
}

AreaObj* FIND_IN(__wrap_)(const AreaObjMgr* self, const TVec3f& rPos) {
    const s32 count = self->mArray.size();
    if (count == 0) {
        return nullptr;
    }
    AreaList& list = findList(self);
    if (list.count != count) {
        if (sAreaReachUsed + count > ARRAY_SIZE(sAreaReach)) {
            return FIND_IN(__real_)(self, rPos);
        }
        list.manager = self;
        list.count = count;
        list.first = &sAreaReach[sAreaReachUsed];
        sAreaReachUsed += count;
        memset(list.first, 0, count * sizeof(AreaReach));
        list.clear.square = 0.0f;
        list.placeState = 0;
    }
    if (list.clear.squaredTo(rPos) < list.clear.square) {
        return nullptr;
    }
    const f32 x = rPos.x - list.place.x, y = rPos.y - list.place.y, z = rPos.z - list.place.z;
    const bool isPlace = list.placeState != 0 && x * x + y * y + z * z < 300.0f * 300.0f;
    if (isPlace && list.placeState == 1) {
        for (u32 i = 0; i < list.nearCount; i++) {
            const u32 number = list.near[i];
            if (!list.first[number].reach.hasNot(rPos) &&
                self->mArray.begin()[number]->isInVolume(rPos)) {
                return self->mArray.begin()[number];
            }
        }
        return nullptr;
    }
    if (!isPlace && gMarioAsks && count > 4 && count < 256) {
        listAreas(self, &list, rPos);
    }
    // Not again near a place where one reached, less than 0 is such a place.
    f32 room = list.clear.square < 0.0f && list.clear.squaredTo(rPos) < 200.0f * 200.0f ? 0.0f
                                                                                      : 1.0e6f;
    AreaObj* const* areas = self->mArray.begin();
    for (s32 i = count - 1; i >= 0; i--) {
        AreaReach& known = list.first[i];
        if (known.area != areas[i]) {
            findReach(areas[i], &known.reach);
            known.area = areas[i];
        }
        if (!known.reach.hasNot(rPos)) {
            room = 0.0f;
            if (areas[i]->isInVolume(rPos)) {
                return areas[i];
            }
        } else if (room != 0.0f) {
            const f32 left = known.reach.distance(rPos);
            room = left < room ? left : room;
        }
    }
    if (room != 0.0f || list.clear.square >= 0.0f ||
        list.clear.squaredTo(rPos) >= 200.0f * 200.0f) {
        list.clear.center = rPos;
        list.clear.square = room != 0.0f ? room * room : -1.0f;
    }
    return nullptr;
}

}  // extern "C"

extern "C" AreaObj* __wrap__ZNK16AreaObjContainer10getAreaObjEPKcRKN9JGeometry5TVec3IfEE(
    const AreaObjContainer* self, const char* pName, const TVec3f& rPos) {
    const u32 name = static_cast< u32 >(reinterpret_cast< uintptr_t >(pName));
    AreaClear& known = sAreaClears[name * 2654435769u >> 25];
    if (known.name == pName && known.clear.squaredTo(rPos) < known.clear.square) {
        return nullptr;
    }
    const AreaObjMgr* const manager =
        __wrap__ZNK16AreaObjContainer10getManagerEPKc(self, pName);
    AreaObj* const area = manager->find_in(rPos);
    if (gMarioAsks && area == nullptr && isWrittenInProgram(pName)) {
        known.name = pName;
        known.clear.center = rPos;
        known.clear.square = FLOAT_MAX;  // none in this galaxy
        if (manager->mArray.size() != 0) {
            const AreaList& list = findList(manager);
            known.clear.square = 0.0f;
            if (list.manager == manager) {
                known.clear = list.clear;
            }
        }
    }
    return area;
}

// No area of this kind is less than "room" from the point.
bool rvlIsFarFromAreas(const char* pKind, const TVec3f& rPos, f32 room) {
    const AreaObjMgr* const manager = MR::getAreaObjManager(pKind);
    if (manager->mArray.size() == 0) {
        return true;
    }
    AreaList& list = findList(manager);
    for (u32 i = 0; i < 2; i++) {
        if (FIND_IN(__wrap_)(manager, rPos) != nullptr || list.manager != manager ||
            list.clear.square < 0.0f) {
            return false;
        }
        if (sqrtf(list.clear.squaredTo(rPos)) + room < sqrtf(list.clear.square)) {
            return true;
        }
        list.clear.square = 0.0f;  // near its side: once more from here
        list.placeState = 0;
    }
    return false;
}

// ##############################################################################################
// # Objects that ask to leave                                                                  #
// #                                                                                            #
// # An object out of view, or dead, asks to leave the lists of movement and of drawing. At     #
// # every step the game read its whole table of objects (12 KB) to find the few that had       #
// # asked. Here their numbers are noted, and only those are read, in the order of the table.   #
// ##############################################################################################
static struct Leaving {
    s16 numbers[128];  // the smallest first
    u32 count;         // goes past the end when they do not fit: then the game's search runs

    void add(const NameObj* pObj) {
        if (count < ARRAY_SIZE(numbers)) {
            u32 place = count;
            for (; place > 0 && numbers[place - 1] > pObj->mExecutorIdx; place--) {
                numbers[place] = numbers[place - 1];
            }
            numbers[place] = pObj->mExecutorIdx;
        }
        count++;
    }
} sLeavingMovement, sLeavingDraw;

static void leaveInOrder(Leaving& rLeaving, bool NameObjExecuteHolder::* pAsked,
                         void (NameObjExecuteInfo::*pLeave)(), void (*pSearch)()) {
    NameObjExecuteHolder* holder =
        MR::getSceneObj< NameObjExecuteHolder >(SceneObj_NameObjExecuteHolder);
    if (holder->*pAsked) {
        if (rLeaving.count <= ARRAY_SIZE(rLeaving.numbers)) {
            for (u32 i = 0; i < rLeaving.count; i++) {
                const s32 number = rLeaving.numbers[i];
                // One twice in the list has left already, and one of the last scene is no one.
                if (number >= 0 && number < holder->mExecuteArraySize) {
                    (holder->mExecuteArray[number].*pLeave)();
                }
            }
            holder->*pAsked = false;
        } else {
            pSearch();
        }
    }
    rLeaving.count = 0;
}

extern "C" {

void __real__ZN2MR28disconnectToSceneTemporarilyEP7NameObj(NameObj*);
void __wrap__ZN2MR28disconnectToSceneTemporarilyEP7NameObj(NameObj* pObj) {
    sLeavingMovement.add(pObj);
    __real__ZN2MR28disconnectToSceneTemporarilyEP7NameObj(pObj);
}

void __real__ZN2MR27disconnectToDrawTemporarilyEP7NameObj(NameObj*);
void __wrap__ZN2MR27disconnectToDrawTemporarilyEP7NameObj(NameObj* pObj) {
    sLeavingDraw.add(pObj);
    __real__ZN2MR27disconnectToDrawTemporarilyEP7NameObj(pObj);
}

void __real__ZN2MR36executeRequirementDisconnectMovementEv();
void __wrap__ZN2MR36executeRequirementDisconnectMovementEv() {
    leaveInOrder(sLeavingMovement, &NameObjExecuteHolder::_19,
                 &NameObjExecuteInfo::executeRequirementDisconnectMovement,
                 __real__ZN2MR36executeRequirementDisconnectMovementEv);
}

void __real__ZN2MR32executeRequirementDisconnectDrawEv();
void __wrap__ZN2MR32executeRequirementDisconnectDrawEv() {
    leaveInOrder(sLeavingDraw, &NameObjExecuteHolder::_1B,
                 &NameObjExecuteInfo::executeRequirementDisconnectDraw,
                 __real__ZN2MR32executeRequirementDisconnectDrawEv);
}

// ##############################################################################################
// # A particle effect by its number                                                            #
// #                                                                                            #
// # The game tried all 3327 for every new one, but each is at the place of its number.         #
// ##############################################################################################
JPAResource* __real__ZNK18JPAResourceManager11getResourceEt(const JPAResourceManager*, u16);
JPAResource* __wrap__ZNK18JPAResourceManager11getResourceEt(const JPAResourceManager* self,
                                                            u16 number) {
    if (number < self->mResNum && self->mpResArr[number]->getUsrIdx() == number) {
        return self->mpResArr[number];
    }
    return __real__ZNK18JPAResourceManager11getResourceEt(self, number);
}

}  // extern "C"
