#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/sfx.hpp>

#include <cue/Util.hpp>

#include <Geode/modify/PlayLayer.hpp>

#include <Geode/binding/UILayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "confetti"

static auto const o = Option::create(THIS_ID)
                          ->setName("Confetti Explosions")
                          ->setDescription("While playing a level, the screen will sometimes cause an explosion of random textures.\n<cl>created by Cheeseworks</c>")
                          ->setCategory(category::obstructive)
                          ->setSillyTier(SillyTier::Low)
                          ->autoRegister();

static constexpr auto g_confettis = std::to_array({
    "diffIcon_02_btn_001.png",
    "explosionIcon_20_001.png",
    "GJ_duplicateObjectBtn2_001.png",
    "diffIcon_10_btn_001.png",
    "modBadge_01_001.png",
    "miniSkull_001.png",
    "secretCoinUI_001.png",
    "secretCoinUI2_001.png",
    "GJ_rewardBtn_001.png",
    "GJ_achImage_001.png",
    "GJ_likesIcon_001.png",
    "btn_chatHistory_001.png",
    "GJ_starsIcon_001.png",
    "GJ_sMagicIcon_001.png",
    "GJ_pointsIcon_001.png",
});

class $modify(ConfettiPlayLayer, PlayLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        if (!on) {
            unschedule(schedule_selector(ConfettiPlayLayer::nextConfetti));
            unschedule(schedule_selector(ConfettiPlayLayer::confetti));

            return;
        };

        scheduleOnce(schedule_selector(ConfettiPlayLayer::nextConfetti), cw::rng::get(0.125f));
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        HORRIBLE_SETUP_INTERFACE_FUNC_NAME();
    }

    void nextConfetti(float) {
        auto delay = cw::rng::get(8.75f, 1.25f);
        log::trace("scheduling confetti in {}s", delay);

        scheduleOnce(schedule_selector(ConfettiPlayLayer::confetti), delay);
    }

    void confetti(float) {
        log::debug("unleashing confetti!");

        cw::sfx::play(sfx::file::bad);
        shakeCamera(0.875f, 2.5f, 0.00875f);

        for (int i = 0; i < cw::rng::get(150, 75); i++) createConfetti();

        scheduleOnce(schedule_selector(ConfettiPlayLayer::nextConfetti), cw::rng::get(0.125f));
    }

    void createConfetti() {
        auto conf = CCSprite::createWithSpriteFrameName(g_confettis[cw::rng::get(g_confettis.size() - 1)]);
        conf->setScale(1.25f * cw::rng::pc());

        auto useY = cw::rng::flip();
        CCPoint const endPos{
            useY ? getScaledContentWidth() + conf->getScaledContentWidth() : getScaledContentWidth() * cw::rng::pc(),
            useY ? getScaledContentHeight() * cw::rng::pc() : getScaledContentHeight() + conf->getScaledContentHeight(),
        };

        auto dur = 0.875f + cw::rng::pc() * 2.5f;

        auto move = CCEaseSineOut::create(CCMoveTo::create(dur, endPos));
        auto rotate = CCEaseSineOut::create(CCRotateBy::create(dur * cw::rng::get(2.5f, 1.0f), (360.0f * (cw::rng::flip() ? 1.0f : -1.0f)) * cw::rng::get(3.75f, 0.875f)));

        auto seq = CCSequence::createWithTwoActions(
            CCSpawn::createWithTwoActions(move, rotate),
            CCCallFuncN::create(this, callfuncN_selector(ConfettiPlayLayer::cleanConfetti))
        );

        m_uiLayer->addChild(conf, CW_HIGHEST_Z);
        conf->runAction(seq);
    }

    void cleanConfetti(CCNode* sender) {
        cue::resetNode(sender);
    }
};

HORRIBLE_TOGGLE_MODIFY(PlayLayer, ConfettiPlayLayer);