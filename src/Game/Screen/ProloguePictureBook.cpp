#include "Game/Screen/ProloguePictureBook.hpp"
#include "Game/LiveActor/Nerve.hpp"
#include "Game/Screen/IconAButton.hpp"
#include "Game/Util/GamePadUtil.hpp"
#include "Game/Util/LayoutUtil.hpp"
#include "Game/Util/ObjUtil.hpp"
#include "Game/Util/SoundUtil.hpp"
#include <JSystem/J3DGraphAnimator/J3DAnimation.hpp>

// Old 3DS: the prologue's pages are open. Their opaque background covers the whole screen, so
// GameScene.cpp leaves out the 3D scene behind them.
#ifdef __OLD3DS__
bool gRvl3DSPictureBookOpen;
#endif

namespace {
    static const s32 sBookPageInfo[] = {0, 350, 700, 1050, 1400, 1748, -1};
};  // namespace

namespace NrvProloguePictureBook {
    NEW_NERVE(ProloguePictureBookActive, ProloguePictureBook, Active);
    NEW_NERVE(ProloguePictureBookPlaying, ProloguePictureBook, Playing);
    NEW_NERVE(ProloguePictureBookKeyWait, ProloguePictureBook, KeyWait);
    NEW_NERVE(ProloguePictureBookEnd, ProloguePictureBook, End);
};  // namespace NrvProloguePictureBook

ProloguePictureBook::ProloguePictureBook() : LayoutActor("プロローグの絵本", true), mIconAButton(), mPage() {
}

void ProloguePictureBook::init(const JMapInfoIter& rIter) {
    MR::connectToSceneLayout(this);
    initLayoutManager("PrologueDemo", 1);
    initNerve(GET_NERVE(ProloguePictureBook, ProloguePictureBookPlaying));

    mIconAButton = MR::createAndSetupIconAButton(this, true, false);

    kill();
}

void ProloguePictureBook::appear() {
    LayoutActor::appear();
    MR::requestMovementOn(mIconAButton);
    MR::startAnim(this, "Prologue", 0);
#ifdef __OLD3DS__
    gRvl3DSPictureBookOpen = true;
#endif
    setNerve(GET_NERVE(ProloguePictureBook, ProloguePictureBookPlaying));
}

void ProloguePictureBook::kill() {
    LayoutActor::kill();
    mIconAButton->kill();
#ifdef __OLD3DS__
    gRvl3DSPictureBookOpen = false;
#endif
}

void ProloguePictureBook::exeActive() {
    J3DFrameCtrl* animCtrl = MR::getAnimCtrl(this, 0);

    if (MR::isAnimStopped(this, 0)) {
        setNerve(GET_NERVE(ProloguePictureBook, ProloguePictureBookEnd));
    }
}

void ProloguePictureBook::exePlaying() {
    J3DFrameCtrl* animCtrl = MR::getAnimCtrl(this, 0);

    if (MR::isAnimStopped(this, 0)) {
        setNerve(GET_NERVE(ProloguePictureBook, ProloguePictureBookEnd));
        return;
    }
    const s32& bookPageInfo = ::sBookPageInfo[mPage + 1];

    if (bookPageInfo < 0) {
        return;
    }

    MR::testSystemPadTriggerDecide();

    if (bookPageInfo > static_cast< s32 >(animCtrl->getFrame())) {
        return;
    }

    animCtrl->setFrame(bookPageInfo - 1.0f);

    setNerve(GET_NERVE(ProloguePictureBook, ProloguePictureBookKeyWait));
}

void ProloguePictureBook::exeKeyWait() {
    J3DFrameCtrl* animCtrl = MR::getAnimCtrl(this, 0);

    if (MR::isFirstStep(this)) {
        mIconAButton->openWithoutMessage();
        animCtrl->setRate(0.0f);
    }

    if (MR::testCorePadTriggerA(WPAD_CHAN0)) {
        MR::startSystemSE("SE_SY_TALK_FOCUS_ITEM");
        mIconAButton->term();

        mPage++;
        animCtrl->setRate(1.0f);

        setNerve(GET_NERVE(ProloguePictureBook, ProloguePictureBookPlaying));
    }
}

void ProloguePictureBook::exeEnd() {
}

bool ProloguePictureBook::isEnd() const {
    return isNerve(GET_NERVE(ProloguePictureBook, ProloguePictureBookEnd));
}

void ProloguePictureBook::control() {
    MR::setLayoutScalePosAtPaneScaleTrans(mIconAButton, this, "AButtonPosition");
}
