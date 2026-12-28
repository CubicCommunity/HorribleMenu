#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/ui/anchor.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/colors.hpp>

#include <cue/Util.hpp>

#include <Geode/modify/PlayLayer.hpp>

#include <Geode/binding/UILayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "black_screen"

static auto const o = Option::create(THIS_ID)
                          ->setName("Black Screen Blink")
                          ->setDescription("The screen can suddenly blink while playing a level.\n<cl>suggested by elite_smiler_ispro</c>")
                          ->setCategory(category::obstructive)
                          ->setSillyTier(SillyTier::Low)
                          ->autoRegister();

class $modify(BlackScreenPlayLayer, PlayLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        if (!on) {
            unschedule(schedule_selector(BlackScreenPlayLayer::showBlackScreen));

            return;
        };

        scheduleOnce(schedule_selector(BlackScreenPlayLayer::showBlackScreen), cw::rng::get(3.75f));
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        HORRIBLE_SETUP_INTERFACE_FUNC_NAME();
    }

    void showBlackScreen(float) {
        log::trace("Showing black screen after delay");

        auto const winSize = CCDirector::sharedDirector()->getWinSize();

        auto blackScreen = CCLayerColor::create();
        blackScreen->setID("blink"_spr);
        blackScreen->setColor(cw::colors::black);
        blackScreen->setAnchorPoint(cw::anchor::center);
        blackScreen->setContentSize(winSize);
        blackScreen->setPosition(winSize / 2.0f);

        m_uiLayer->addChild(blackScreen, CW_HIGHEST_Z);

        // Schedule removal after 0.5 seconds, then schedule to show again after a random delay
        blackScreen->runAction(CCSequence::createWithTwoActions(CCDelayTime::create(cw::rng::get(0.25f, 0.125f)), CCCallFuncN::create(this, callfuncN_selector(BlackScreenPlayLayer::removeBlackScreen))));
    }

    void removeBlackScreen(CCNode* sender) {
        cue::resetNode(sender);

        auto delay = cw::rng::get(2.5f);
        log::debug("Black screen will appear again after {} seconds", delay);

        scheduleOnce(schedule_selector(BlackScreenPlayLayer::showBlackScreen), delay);
    }
};

HORRIBLE_TOGGLE_MODIFY(PlayLayer, BlackScreenPlayLayer);