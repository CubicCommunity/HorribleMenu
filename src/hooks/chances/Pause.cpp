#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>

#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "pauses"

static auto const o = Option::create(THIS_ID)
                          ->setName("Random Pause Chance")
                          ->setDescription("While playing a level, it will randomly pause itself.\n<cl>suggested by DragonixGD</c>")
                          ->setCategory(category::chances)
                          ->setSillyTier(SillyTier::Low)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(PausePlayLayer, PlayLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        uint8_t chance = options::getChance(THIS_ID);
    };

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        if (!on) {
            unschedule(schedule_selector(PausePlayLayer::pause));

            return;
        };

        nextPause();
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        HORRIBLE_SETUP_INTERFACE_FUNC_NAME();
    }

    void nextPause() {
        log::trace("scheduling pause");
        scheduleOnce(schedule_selector(PausePlayLayer::pause), cw::rng::get(15.0f, 3.0f) * cw::rng::chanceToDelayPct(m_fields->chance));
    }

    void pause(float) {
        nextPause();
        pauseGame(true);
    }
};

HORRIBLE_TOGGLE_MODIFY(PlayLayer, PausePlayLayer);