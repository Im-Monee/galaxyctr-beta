#include "Game/System/GameSystem.hpp"
#include "Game/LiveActor/Nerve.hpp"
#include "Game/NameObj/NameObjRegister.hpp"
#include "Game/Screen/HomeButtonLayout.hpp"
#include "Game/Screen/SystemWipeHolder.hpp"
#include "Game/System/AudSystemWrapper.hpp"
#include "Game/System/DrawSyncManager.hpp"
#include "Game/System/FileRipper.hpp"
#include "Game/System/GameSequenceDirector.hpp"
#include "Game/System/GameSequenceFunction.hpp"
#include "Game/System/GameSystemDimmingWatcher.hpp"
#include "Game/System/GameSystemErrorWatcher.hpp"
#include "Game/System/GameSystemException.hpp"
#include "Game/System/GameSystemFontHolder.hpp"
#include "Game/System/GameSystemFrameControl.hpp"
#include "Game/System/GameSystemFunction.hpp"
#include "Game/System/GameSystemObjHolder.hpp"
#include "Game/System/GameSystemResetAndPowerProcess.hpp"
#include "Game/System/GameSystemSceneController.hpp"
#include "Game/System/GameSystemStationedArchiveLoader.hpp"
#include "Game/System/HeapMemoryWatcher.hpp"
#include "Game/System/HomeButtonStateNotifier.hpp"
#include "Game/System/MainLoopFramework.hpp"
#include "Game/Util/MathUtil.hpp"
#include "Game/Util/MemoryUtil.hpp"
#include "Game/Util/MutexHolder.hpp"
#include "Game/Util/NerveUtil.hpp"
#include "Game/Util/SequenceUtil.hpp"
#include "Game/Util/SingletonHolder.hpp"
#include "Game/Util/SystemUtil.hpp"
#include <JSystem/JKernel/JKRAram.hpp>
#include <JSystem/JKernel/JKRExpHeap.hpp>
#include <nw4r/lyt/init.h>
#include <revolution.h>

#define GX_FIFO_SIZE 0x80000

#define INIT_AUDIO_KEY "オーディオ初期化"  // "Audio Initialization"

namespace NrvGameSystem {
    NEW_NERVE(GameSystemInitializeAudio, GameSystem, InitializeAudio);
    NEW_NERVE(GameSystemInitializeLogoScene, GameSystem, InitializeLogoScene);
    NEW_NERVE(GameSystemLoadStationedArchive, GameSystem, LoadStationedArchive);
    NEW_NERVE(GameSystemWaitForReboot, GameSystem, WaitForReboot);
    NEW_NERVE(GameSystemNormal, GameSystem, Normal);
};  // namespace NrvGameSystem

#ifdef __MWERKS__
void main(void) {
#else
// The platform layer owns the real main() and calls into the game from there.
extern "C" void smgMain(void) {
#endif
    OSInitFastCast();
    DVDInit();
    VIInit();
    HeapMemoryWatcher::createRootHeap();
    OSInitMutex(&MR::MutexHolder< 0 >::sMutex);
    OSInitMutex(&MR::MutexHolder< 1 >::sMutex);
    OSInitMutex(&MR::MutexHolder< 2 >::sMutex);
    nw4r::lyt::LytInit();
    MR::setLayoutDefaultAllocator();
    SingletonHolder< HeapMemoryWatcher >::init();
    SingletonHolder< HeapMemoryWatcher >::get()->setCurrentHeapToStationedHeap();
    FileRipper::setup(0x20000, MR::getStationedHeapNapa());
    GameSystemException::init();
    MR::initAcosTable();
    SingletonHolder< GameSystem >::init();
    SingletonHolder< GameSystem >::get()->init();

    GameSystem* pGameSystem = SingletonHolder< GameSystem >::get();

    while (true) {
        pGameSystem->frameLoop();
    }
}

GameSystem::GameSystem()
    : NerveExecutor("GameSystem"), mFifoBase(nullptr), mSequenceDirector(nullptr), mErrorWatcher(nullptr), mFontHolder(nullptr),
      mFrameControl(nullptr), mObjHolder(nullptr), mSceneController(nullptr), mStationedArchiveLoader(nullptr), mHomeButtonLayout(nullptr),
      mSystemWipeHolder(nullptr), mHomeButtonStateNotifier(nullptr), mIsExecuteLoadSystemArchive(false) {
}

void GameSystem::init() {
#ifdef __3DS__
    // 3DS (NW4C audio): no JAudio wave is loaded into the dummy ARAM (platform/3ds/snd/
    // OverwriteJAudio.cpp), so its audio part is 1 MB instead of 14 (HeapMemoryWatcher.cpp,
    // AudParams.cpp): the streams' blocks and the wave archives' placeholders.
    JKRAram::create(0x100000, 0xFFFFFFFF, 8, 7, 3);
#else
    JKRAram::create(0xE00000, 0xFFFFFFFF, 8, 7, 3);
#endif
    mObjHolder = new GameSystemObjHolder();
    mFontHolder = new GameSystemFontHolder();
    mFontHolder->createFontFromEmbeddedData();
    initNerve(GET_NERVE(GameSystem, GameSystemInitializeAudio));
    mSequenceDirector = new GameSequenceDirector();
    initGX();
    DrawSyncManager::start(0x300, 15);
    mSceneController = new GameSystemSceneController();
    mObjHolder->init();
    mErrorWatcher = new GameSystemErrorWatcher();
    mFrameControl = new GameSystemFrameControl();
    SingletonHolder< GameSystemResetAndPowerProcess >::init();
    SingletonHolder< GameSystemResetAndPowerProcess >::get()->initWithoutIter();
    mStationedArchiveLoader = new GameSystemStationedArchiveLoader();
    mHomeButtonLayout = new HomeButtonLayout();
    mHomeButtonStateNotifier = new HomeButtonStateNotifier();
    mDimmingWatcher = new GameSystemDimmingWatcher();
    setNerve(GET_NERVE(GameSystem, GameSystemInitializeAudio));
}

bool GameSystem::isExecuteLoadSystemArchive() const {
    return mIsExecuteLoadSystemArchive;
}

bool GameSystem::isDoneLoadSystemArchive() const {
    return isNerve(GET_NERVE(GameSystem, GameSystemNormal));
}

void GameSystem::startToLoadSystemArchive() {
    mIsExecuteLoadSystemArchive = true;

    SingletonHolder< HeapMemoryWatcher >::get()->setCurrentHeapToStationedHeap();
    SingletonHolder< NameObjRegister >::get()->setCurrentHolder(mObjHolder->mObjHolder);
    setNerve(GET_NERVE(GameSystem, GameSystemLoadStationedArchive));
}

void GameSystem::exeInitializeAudio() {
    if (MR::isFirstStep(this)) {
        MR::startFunctionAsyncExecute(MR::Functor(mObjHolder, &GameSystemObjHolder::createAudioSystem), 14, INIT_AUDIO_KEY);
    }

    updateSceneController();

    if (MR::isEndFunctionAsyncExecute(INIT_AUDIO_KEY) && mObjHolder->mAudioSystem->isLoadDoneWaveDataAtSystemInit()) {
        MR::waitForEndFunctionAsyncExecute(INIT_AUDIO_KEY);
        setNerve(GET_NERVE(GameSystem, GameSystemInitializeLogoScene));
    }
}

void GameSystem::exeInitializeLogoScene() {
    if (GameSystemFunction::isResetProcessing()) {
        setNerve(GET_NERVE(GameSystem, GameSystemWaitForReboot));
    } else {
        if (MR::isFirstStep(this)) {
            MR::requestChangeScene("Logo");
        }

        updateSceneController();
    }
}

void GameSystem::exeLoadStationedArchive() {
    mStationedArchiveLoader->update();
    updateSceneController();

    if (mStationedArchiveLoader->isDone()) {
        setNerve(GET_NERVE(GameSystem, GameSystemNormal));
    }
}

void GameSystem::exeWaitForReboot() {
}

void GameSystem::exeNormal() {
    updateSceneController();
    mStationedArchiveLoader->update();
}

void GameSystem::initGX() {
    // 3DS: nothing to do here: the Wii branch works with GX, which the 3DS build does not have
    // (DETAILS.md, section 5).
#ifdef __3DS__
    return;
#else
    if (mFifoBase == nullptr) {
        mFifoBase = new (32) u8[GX_FIFO_SIZE];
    }

    GXInit(mFifoBase, GX_FIFO_SIZE);
#endif
}

void GameSystem::initAfterStationedResourceLoaded() {
    mFontHolder->createFontFromFile();
    mObjHolder->initAfterStationedResourceLoaded();
    mHomeButtonLayout->initWithoutIter();
    mErrorWatcher->initAfterResourceLoaded();
    mSystemWipeHolder = MR::createSystemWipeHolder();
    mSceneController->initAfterStationedResourceLoaded();
    mSequenceDirector->initAfterResourceLoaded();
}

void GameSystem::prepareReset() {
    mStationedArchiveLoader->prepareReset();
}

inline bool isSystemWaitForReboot(const GameSystem* pGameSystem) {
    return pGameSystem->isNerve(GET_NERVE(GameSystem, GameSystemWaitForReboot));
}

inline bool isSystemNormal(const GameSystem* pGameSystem) {
    return pGameSystem->isNerve(GET_NERVE(GameSystem, GameSystemNormal));
}

bool GameSystem::isPreparedReset() const {
    return isSystemWaitForReboot(this) || isSystemNormal(this) || mStationedArchiveLoader->isPreparedReset();
}

#ifdef __3DS__
// Phase timing for the 3DS port's frame log (platform/3ds/gx/processor.cpp).
extern "C" void rvlGXFramePhase(int phase);
#define FRAME_PHASE(n) rvlGXFramePhase(n)
extern "C" void rvlGXDebugSetFramePhase(int phase);
#define DEBUG_FRAME_PHASE(n) rvlGXDebugSetFramePhase(n)
#include <host.h>
#else
#define FRAME_PHASE(n)
#ifdef __3DS__
#define DEBUG_FRAME_PHASE(n)
#endif
#endif

#ifdef __3DS__
// Parts of the update outside the scene categories, timed for the 3DS profile log as kind "sys"
// (platform/3ds/gx/native_submit.cpp).
extern "C" void rvlGXCategoryMark(int kind, int type, unsigned long long* pMark);
extern "C" void rvlGXCategoryEnd(int kind, int type, const unsigned long long* pMark);
namespace {
    struct SysTimer {
        SysTimer(int type) : mType(type) { rvlGXCategoryMark(6, type, mMark); }
        ~SysTimer() { rvlGXCategoryEnd(6, mType, mMark); }
        int mType;
        unsigned long long mMark[2];
    };
};  // namespace
#define SYS_TIMER(type) SysTimer sysTimer##type(type)
#else
#define SYS_TIMER(type)
#endif

void GameSystem::frameLoop() {
    // 3DS: the frame phase, for the stall report (debug.c).
#ifdef __3DS__
    DEBUG_FRAME_PHASE(1);
#endif
    FRAME_PHASE(0);
    MainLoopFramework::sManager->beginRender();
#ifdef __3DS__
    DEBUG_FRAME_PHASE(2);
    // A frame the 3DS drops (the game catching up after a slow one) is not drawn: the GPU shows
    // one frame per vertical blank and would throw its draws away, 14-17 ms of CPU in Good Egg.
    if (!hostGfxFrameDropped()) {
        draw();
    }
#else
    draw();
#endif
    FRAME_PHASE(1);
    // 3DS: the frame phase, for the stall report (debug.c).
#ifdef __3DS__
    DEBUG_FRAME_PHASE(3);
#endif
    MainLoopFramework::sManager->endRender();
    FRAME_PHASE(2);
    // 3DS: the frame phase, for the stall report (debug.c).
#ifdef __3DS__
    DEBUG_FRAME_PHASE(4);
#endif
    update();
    FRAME_PHASE(3);
    // 3DS: the frame phase, for the stall report (debug.c).
#ifdef __3DS__
    DEBUG_FRAME_PHASE(5);
#endif
    calcAnim();
    FRAME_PHASE(4);
    // 3DS: the frame phase, for the stall report (debug.c).
#ifdef __3DS__
    DEBUG_FRAME_PHASE(6);
#endif
    mObjHolder->captureIfAllowForScreenPreserver();
    // 3DS: the frame phase, for the stall report (debug.c).
#ifdef __3DS__
    DEBUG_FRAME_PHASE(7);
#endif
    MainLoopFramework::sManager->endFrame();
    // 3DS: the frame phase, for the stall report (debug.c).
#ifdef __3DS__
    DEBUG_FRAME_PHASE(8);
#endif
    MainLoopFramework::sManager->waitForRetrace();
    // 3DS: the frame phase, for the stall report (debug.c).
#ifdef __3DS__
    DEBUG_FRAME_PHASE(0);
#endif
    FRAME_PHASE(5);
}

void GameSystem::draw() {
    mSceneController->drawScene();
    mSequenceDirector->draw();
    mObjHolder->drawStarPointer();
    mObjHolder->drawBeforeEndRender();

    if (mSystemWipeHolder != nullptr) {
        mSystemWipeHolder->draw();
    }

    mErrorWatcher->draw();
    mHomeButtonLayout->draw();
    SingletonHolder< GameSystemResetAndPowerProcess >::get()->draw();
}

void GameSystem::update() {
    SingletonHolder< GameSystemResetAndPowerProcess >::get()->movement();
    // 3DS: the same calls, timed for the profile log (SYS_TIMER).
#ifdef __3DS__
    {
        SYS_TIMER(5);
#endif
        mSceneController->checkRequestAndChangeScene();
    // 3DS: the same calls, timed for the profile log (SYS_TIMER).
#ifdef __3DS__
    }
    {
        SYS_TIMER(4);
#endif
        mObjHolder->update();
    // 3DS: ends the timed part above.
#ifdef __3DS__
    }
#endif
    mHomeButtonLayout->movement();

    if (!mHomeButtonLayout->isActive()) {
        mErrorWatcher->movement();
    }

    mDimmingWatcher->_5 = mErrorWatcher->isWarning() || mHomeButtonLayout->isActive() || GameSequenceFunction::isActiveSaveDataHandleSequence();
    mDimmingWatcher->update();
    SYS_TIMER(6);  // the nerve, where the scene updates
    updateNerve();
}

void GameSystem::updateSceneController() {
    bool isSceneUpdate = true;
    bool isResetProcessing = SingletonHolder< GameSystemResetAndPowerProcess >::get()->isActive();

    mObjHolder->updateAudioSystem();

    if (isResetProcessing) {
        isSceneUpdate = false;
    }

    if (mHomeButtonLayout->isActive()) {
        isSceneUpdate = false;
    }

    if (GameSystemFunction::isOccurredSystemWarning()) {
        isSceneUpdate = false;
    }

    mHomeButtonStateNotifier->update(mHomeButtonLayout->isActive() || GameSystemFunction::isOccurredSystemWarning());

    if (isSceneUpdate || isResetProcessing) {
        mSequenceDirector->update();
    }

    if (isSceneUpdate || mSceneController->isFirstUpdateSceneNerveNormal()) {
        if (mSystemWipeHolder != nullptr) {
            mSystemWipeHolder->movement();
        }

        mSceneController->updateScene();
    }

    if (isResetProcessing) {
        mSceneController->updateSceneDuringResetProcessing();
    }
}

void GameSystem::calcAnim() {
    mSceneController->calcAnimScene();

    if (mSystemWipeHolder != nullptr) {
        mSystemWipeHolder->calcAnim();
    }
}
