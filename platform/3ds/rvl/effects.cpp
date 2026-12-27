// ##############################################################################################
// # Effects nobody sees (Old 3DS)                                                              #
// #                                                                                            #
// # An Old 3DS draws no 3D effects in a galaxy (GameScene::draw3D), but the game still waits   #
// # for the end of some, and their particles come out of the same store as those of the drawn  #
// # ones. That end is all there is to know of them: an effect goes on until its last particle  #
// # dies. So a particle gets the loop it will die in when it is born, and nothing is           #
// # calculated in between: no place, colour or size. An effect takes the same random numbers   #
// # as if it were calculated, because they decide how long the next particles live.            #
// #                                                                                            #
// # The groups of such effects are in gJPAUndrawnGroups (ParticleCalcExecutor.cpp). The linker #
// # puts the functions below in the place of the game's (tools/3ds/configure.py, "rule link"). #
// # Test: tools/3ds/tests/effects, and the hashes of tools/3ds/tests/world.                    #
// ##############################################################################################
#include "Game/Effect/EffectSystem.hpp"
#include "Game/Effect/EffectSystemUtil.hpp"
#include "Game/Effect/MultiEmitterCallBack.hpp"
#include "Game/Effect/ParticleEmitter.hpp"
#include "Game/Effect/ParticleEmitterHolder.hpp"
#include <JSystem/JParticle/JPAChildShape.hpp>
#include <JSystem/JParticle/JPADynamicsBlock.hpp>
#include <JSystem/JParticle/JPAEmitter.hpp>
#include <JSystem/JParticle/JPAEmitterManager.hpp>
#include <JSystem/JParticle/JPAExtraShape.hpp>
#include <JSystem/JParticle/JPAFieldBlock.hpp>
#include <JSystem/JParticle/JPAParticle.hpp>
#include <JSystem/JParticle/JPAResource.hpp>

extern u32 gJPAUndrawnGroups;  // JPAResource.cpp, bit n: group n

typedef JPANode< JPABaseParticle > Node;
typedef JPAList< JPABaseParticle > List;

// What is kept of a particle, in its own place of the store. The loops are those of its effect
// (JPABaseEmitter::mTick).
struct Unseen {
    s32 dies;
    union {
        Node* last;     // of the ones after it that die in the same loop
        s32 nextChild;  // for a parent: the loop of its next children
    };
    s32 born;
};
static inline Unseen& of(Node* pNode) { return reinterpret_cast< Unseen& >(pNode->mData); }

// What an effect needs, found once and kept in free bits of JPABaseEmitter::mStatus.
enum {
    KNOWN = 0x10000,
    HAS_CALLBACK = 0x20000,   // one that does more than move and colour it (MarioEffect)
    HAS_CHILDREN = 0x40000,
    HAS_KEYS = 0x80000,
    IS_RANDOM = 0x100000,     // lives or numbers of particles are random
    AGE_IS_RANDOM = 0x200000  // and its particles take random numbers as they get older
};

extern "C" const void* const _ZTV20MultiEmitterCallBack[];

static u32 findNeeds(JPABaseEmitter* emitter) {
    const JPAResource* const resource = emitter->mpRes;
    const JPADynamicsBlock* const dynamics = resource->getDyn();
    const JPAEmitterCallBack* const callBack = emitter->mpEmtrCallBack;
    u32 needs = KNOWN;
    // MultiEmitterCallBack gives an effect only its place, size and colour.
    if (callBack != nullptr &&
        *reinterpret_cast< const void* const* >(callBack) != _ZTV20MultiEmitterCallBack + 2) {
        needs |= HAS_CALLBACK;
    }
    if (resource->getCsp() != nullptr) {
        needs |= HAS_CHILDREN;
    }
    if (resource->mKeyBlockNum != 0) {
        needs |= HAS_KEYS;
    }
    if (dynamics->getLifetimeRndm() != 0.0f || dynamics->getRateRndm() != 0.0f) {
        needs |= IS_RANDOM;
        for (u32 i = 0; i < resource->mFieldBlockNum; i++) {
            if (resource->mpFieldBlocks[i]->getType() == 5) {  // JPAFieldRandom
                needs |= AGE_IS_RANDOM;
            }
        }
    }
    return needs;
}

// ##############################################################################################
// # The random numbers                                                                         #
// #                                                                                            #
// # An effect whose particles have a callback or children always took the numbers of the whole #
// # calculation. The others took only the one of a particle's life, since they were not drawn. #
// ##############################################################################################
static inline bool takesAllNumbers(const JPABaseEmitter* emitter) {
    return emitter->mpPtclCallBack != nullptr || (emitter->mStatus & HAS_CHILDREN) != 0;
}

// Leaves out count numbers of JPARandom::get_rndm_u: 2 steps at once, then 4, 8...
static void skipNumbers(JPARandom& rRandom, u32 count) {
    u32 factor = 0x19660d, sum = 0x3c6ef35f;
    for (; count != 0; count >>= 1) {
        if ((count & 1) != 0) {
            rRandom.mSeed = rRandom.mSeed * factor + sum;
        }
        sum *= factor + 1;
        factor *= factor;
    }
}

// The numbers for a new particle's place (JPADynamicsBlock.cpp), before the one of its life.
static u32 countForPlace(const JPADynamicsBlock& rDynamics) {
    static const u8 COUNTS[2][8] = {{3, 3, 3, 2, 3, 2, 1}, {3, 1, 3, 2, 3, 1, 0}};
    const bool isRegular = (rDynamics.getFlag() & JPADynFlag_FixedInterval) != 0;
    return COUNTS[isRegular][rDynamics.getVolumeType()];
}

// The ones after it: speed, turn, size and so on (JPABaseParticle::init_p).
static u32 countForRest(const JPABaseEmitter& rEmitter) {
    u32 count = 3;
    count += rEmitter.mDirSpeed != 0.0f ? 2 : 0;
    count += rEmitter.mRndmDirSpeed != 0.0f ? 3 : 0;
    if (const JPAExtraShape* shape = rEmitter.mpRes->getEsp()) {
        count += shape->isEnableScaleAnm() ? 1 : 0;
        count += shape->isEnableAlphaFlick() ? 1 : 0;
        count += shape->isEnableRotateAnm() ? 3 : 0;
    }
    return count;
}

// A child's (JPABaseParticle::init_c).
static u32 countForChild(const JPAChildShape& rShape) {
    return rShape.getPosRndm() != 0.0f ? 8 : 4;
}

// The ones that push particles of this age around (JPAFieldRandom::calc).
static u32 countForAge(const JPAResource& rResource, s32 age) {
    u32 count = 0;
    for (u32 i = 0; i < rResource.mFieldBlockNum; i++) {
        JPAFieldBlock& block = *rResource.mpFieldBlocks[i];
        if (block.getType() == 5 &&
            (age == 0 || (block.getCycle() != 0 && age % block.getCycle() == 0))) {
            count += 3;
        }
    }
    return count;
}

// ##############################################################################################
// # The particles                                                                              #
// #                                                                                            #
// # The list of an effect begins with the last to die, so that each loop looks only at its     #
// # end. A new particle finds its place there by the loops, not by the particles: many can die #
// # in the same one. Children all live the same time, so the last born is the last to die.     #
// # Parents stay in the order of their birth: in each loop they can die or have children, and  #
// # if the store runs out the first ones get the places left.                                  #
// ##############################################################################################
static void insert(List& rList, Node* pNode) {
    const s32 dies = of(pNode).dies;
    Node *before = nullptr, *after = rList.getFirst();
    while (after != nullptr && of(after).dies > dies) {
        before = of(after).last;
        after = before->mpNext;
    }
    of(pNode).last = after != nullptr && of(after).dies == dies ? of(after).last : pNode;
    pNode->mpPrev = before;
    pNode->mpNext = after;
    (before != nullptr ? before->mpNext : rList.mpFirst) = pNode;
    (after != nullptr ? after->mpPrev : rList.mpLast) = pNode;
    rList.mNum++;
}

static void removeDead(List& rList, List& rStore, s32 now) {
    for (Node* last; (last = rList.getLast()) != nullptr && now >= of(last).dies;) {
        rStore.push_front(rList.pop_back());
    }
}

static JPABaseParticle* createUnseen(JPABaseEmitter* emitter) {
    List& store = *emitter->mpPtclPool;
    if (store.getNum() == 0) {
        return nullptr;
    }
    Node* const node = store.pop_front();
    const JPADynamicsBlock& dynamics = *emitter->mpRes->getDyn();
    const bool takesAll = takesAllNumbers(emitter) && (emitter->mStatus & IS_RANDOM) != 0;
    if (takesAll) {
        skipNumbers(emitter->mRndm, countForPlace(dynamics));
    }
    // As in JPABaseParticle::init_p.
    const s16 life =
        (1.0f - dynamics.getLifetimeRndm() * emitter->get_r_f()) * emitter->mLifeTime;
    if (takesAll) {
        skipNumbers(emitter->mRndm, countForRest(*emitter));
    }
    const s32 now = emitter->mTick;
    of(node).born = now;
    of(node).dies = now + life;
    if ((emitter->mStatus & HAS_CHILDREN) == 0) {
        insert(emitter->mAlivePtclBase, node);
    } else {
        // As in JPABaseParticle::canCreateChild.
        of(node).nextChild = now + (int)((life - 1) * emitter->mpRes->getCsp()->getTiming());
        emitter->mAlivePtclBase.push_front(node);
    }
    return &node->mData;
}

// Returns how many random numbers the loop took.
static u32 ageParents(JPABaseEmitter* emitter, bool countsAges) {
    const JPAResource& resource = *emitter->mpRes;
    const JPAChildShape& shape = *resource.getCsp();
    List &store = *emitter->mpPtclPool, &children = emitter->mAlivePtclChld;
    const s32 now = emitter->mTick;
    u32 count = 0;
    for (Node *node = emitter->mAlivePtclBase.getFirst(), *next; node != nullptr; node = next) {
        next = node->getNext();
        Unseen& parent = of(node);
        if (now >= parent.dies) {
            store.push_front(emitter->mAlivePtclBase.erase(node));
            continue;
        }
        if (countsAges) {
            count += countForAge(resource, now - parent.born);
        }
        if (now == parent.nextChild) {
            parent.nextChild += shape.getStep() + 1;
            for (int i = shape.getRate(); i > 0 && store.getNum() != 0; i--) {
                Node* const child = store.pop_front();
                of(child).born = now;
                of(child).dies = now + shape.getLife();
                children.push_front(child);
                count += countForChild(shape);
            }
        }
    }
    removeDead(children, store, now);
    if (countsAges && shape.isFieldAffected()) {
        for (Node* node = children.getFirst(); node != nullptr; node = node->getNext()) {
            const s32 age = now - of(node).born;
            count += age != 0 ? countForAge(resource, age) : 0;
        }
    }
    return count;
}

// ##############################################################################################
// # A loop of an effect                                                                        #
// ##############################################################################################
static bool sIsUnseen;  // the particles being created are of an effect nobody sees

// The steps of JPAResource::calc. True: the effect is over.
static bool calcUnseen(JPAEmitterWorkData* work, JPABaseEmitter* emitter) {
    // Once it has begun, it has waited for its first frame.
    if (emitter->mTick == 0 && !emitter->processTillStartFrame()) {
        return false;
    }
    if (emitter->processTermination()) {
        return true;
    }
    if ((emitter->mStatus & KNOWN) == 0) {
        emitter->mStatus |= findNeeds(emitter);
    }
    const u32 needs = emitter->mStatus;
    const bool isCalculated = (needs & JPAEmtrStts_StopCalc) == 0;
    const bool isGrowing = isCalculated && (needs & JPAEmtrStts_EnableDeleteEmitter) == 0;
    if ((needs & HAS_KEYS) != 0 && isGrowing && (needs & JPAEmtrStts_RateStepEmit) != 0) {
        work->mpEmtr = emitter;
        emitter->mpRes->calcKey(work);
    }
    if ((needs & HAS_CALLBACK) != 0) {
        emitter->mpEmtrCallBack->execute(emitter);
        if (emitter->checkStatus(JPAEmtrStts_Delete)) {
            return true;
        }
    }
    if (isGrowing) {
        work->mpEmtr = emitter;
        work->mpRes = emitter->mpRes;
        sIsUnseen = true;
        emitter->mpRes->getDyn()->create(work);
        sIsUnseen = false;
    }
    if ((needs & HAS_CALLBACK) != 0) {
        emitter->mpEmtrCallBack->executeAfter(emitter);
        if (emitter->checkStatus(JPAEmtrStts_Delete)) {
            return true;
        }
    }
    if (!isCalculated) {
        return false;
    }
    // The numbers taken from here on count only if more particles are to come.
    const bool countsAges =
        (needs & AGE_IS_RANDOM) != 0 && isGrowing && takesAllNumbers(emitter);
    u32 count = 0;
    if ((needs & HAS_CHILDREN) != 0) {
        count = ageParents(emitter, countsAges);
    } else {
        const s32 now = emitter->mTick;
        List& particles = emitter->mAlivePtclBase;
        removeDead(particles, *emitter->mpPtclPool, now);
        if (countsAges) {
            for (Node* node = particles.getFirst(); node != nullptr; node = node->getNext()) {
                count += countForAge(*emitter->mpRes, now - of(node).born);
            }
        }
    }
    if (count != 0) {
        skipNumbers(emitter->mRndm, count);
    }
    emitter->mTick++;
    return false;
}

// ##############################################################################################
// # The places of the effects                                                                  #
// #                                                                                            #
// # A galaxy has 256 to 512 places for effects, drawn or not, and the game looks at all of     #
// # them in every loop for the ones that are over. A new effect always takes the first free    #
// # place, so the last ones stay empty: the search ends at the last one in use.                #
// ##############################################################################################
static struct {
    const ParticleEmitterHolder* holder;
    s32 count;  // from this place on they are all empty
} sPlaces;

extern "C" {

JPABaseParticle* __real__ZN14JPABaseEmitter14createParticleEv(JPABaseEmitter*);
JPABaseParticle* __wrap__ZN14JPABaseEmitter14createParticleEv(JPABaseEmitter* self) {
    return sIsUnseen ? createUnseen(self) : __real__ZN14JPABaseEmitter14createParticleEv(self);
}

void __real__ZN17JPAEmitterManager4calcEh(JPAEmitterManager*, u8);
void __wrap__ZN17JPAEmitterManager4calcEh(JPAEmitterManager* self, u8 group) {
    if ((gJPAUndrawnGroups >> group & 1) == 0) {
        __real__ZN17JPAEmitterManager4calcEh(self, group);
        return;
    }
    const JSUList< JPABaseEmitter >& list = self->pEmtrUseList[group];
    JSULink< JPABaseEmitter >* next;
    for (JSULink< JPABaseEmitter >* link = list.getFirst(); link != nullptr; link = next) {
        next = link->getNext();
        JPABaseEmitter* const emitter = link->getObject();
        if (calcUnseen(self->pWd, emitter) && !emitter->checkStatus(0x200)) {
            self->forceDeleteEmitter(emitter);
        }
    }
}

ParticleEmitter* __real__ZN21ParticleEmitterHolder28findAvailableParticleEmitterEv(
    ParticleEmitterHolder*);
ParticleEmitter* __wrap__ZN21ParticleEmitterHolder28findAvailableParticleEmitterEv(
    ParticleEmitterHolder* self) {
    ParticleEmitter* const place =
        __real__ZN21ParticleEmitterHolder28findAvailableParticleEmitterEv(self);
    if (place != nullptr && self == sPlaces.holder) {
        const s32 count = place - self->mEmitters.begin() + 1;
        sPlaces.count = count > sPlaces.count ? count : sPlaces.count;
    }
    return place;
}

void __wrap__ZN21ParticleEmitterHolder6updateEb(ParticleEmitterHolder* self, bool isPaused) {
    const s32 size = self->mEmitters.size();
    const s32 count = self == sPlaces.holder && sPlaces.count < size ? sPlaces.count : size;
    ParticleEmitter* const places = self->mEmitters.begin();
    s32 used = 0;
    for (s32 i = 0; i < count; i++) {
        ParticleEmitter& place = places[i];
        JPABaseEmitter* const emitter = place.mEmitter;
        if (emitter == nullptr) {
            continue;
        }
        // Only the effects of group 1 go on during a pause.
        if (isPaused == (emitter->getGroupID() == 1)) {
            if (emitter->isEnableDeleteEmitter()) {
                self->mEffectSystem->forceDeleteEmitter(&place);
                continue;
            }
            if (!place.mStopped) {
                if (MR::Effect::getLinkSingleEmitter(emitter) != nullptr) {
                    emitter->getEmitterCallBackPtr()->init(emitter);
                }
                place.mStopped = true;
            }
        }
        used = i + 1;
    }
    sPlaces.holder = self;
    sPlaces.count = used;
}

}  // extern "C"
