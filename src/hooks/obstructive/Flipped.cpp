#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>

#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "flipped"

static auto const o = Option::create(THIS_ID)
                          ->setName("FLIPPED")
                          ->setDescription("Sometimes while playing, your entire screen will just do a flip!\n<cl>created by Cheeseworks</c>")
                          ->setCategory(category::obstructive)
                          ->setSillyTier(SillyTier::High)
                          ->autoRegister();

class $modify(FlippedPlayLayer, PlayLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        uint8_t chance = options::getChance(THIS_ID);
    };

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        if (!on) {
            unschedule(schedule_selector(FlippedPlayLayer::flip));

            return;
        };

        nextFlip();
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        HORRIBLE_SETUP_INTERFACE_FUNC_NAME();
    }

    void nextFlip() {
        log::trace("scheduling flip");
        if (!m_hasCompletedLevel) scheduleOnce(schedule_selector(FlippedPlayLayer::flip), cw::rng::get(10.0f, 2.5f) * cw::rng::chanceToDelayPct(m_fields->chance));
    }

    void flip(float) {
        if (cw::rng::chance(m_fields->chance)) runAction(
            CCSequence::createWithTwoActions(
                CCEaseSineOut::create(CCRotateBy::create(0.875f, 180.0f)),
                CCCallFunc::create(this, callfunc_selector(FlippedPlayLayer::finishFlip))
            )
        );
    }

    void finishFlip() {
        queueInMainThread([self = WeakRef(this)]() {
            if (auto s = self.lock()) s->nextFlip();
        });
    }
};

HORRIBLE_TOGGLE_MODIFY(PlayLayer, FlippedPlayLayer);