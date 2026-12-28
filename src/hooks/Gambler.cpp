#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/sfx.hpp>

#include <Geode/ui/Notification.hpp>

#include <Geode/modify/PlayLayer.hpp>

#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "gambler"

static auto const o = Option::create(THIS_ID)
                          ->setName("Ending Gamble")
                          ->setDescription("When reaching 95% in a level, you have a 50/50 chance at randomly being blasted way far back.\n<cl>suggested by Timered</c>")
                          ->setCategory(category::misc)
                          ->setSillyTier(SillyTier::High)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(GamblerPlayLayer, PlayLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        bool triggered = false;
    };

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        if (!on) {
            unschedule(schedule_selector(GamblerPlayLayer::gamblerCheck));

            return;
        };

        schedule(schedule_selector(GamblerPlayLayer::gamblerCheck), 0.125f);
    }

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        HORRIBLE_SETUP_INTERFACE_FUNC_NAME();

        return true;
    }

    void fullReset() {
        PlayLayer::fullReset();
        schedule(schedule_selector(GamblerPlayLayer::gamblerCheck), 0.125f);
        log::trace("gambler full reset");
    }

    void gamblerCheck(float) {
        // detect the moment the player first reaches or crosses 95
        if (getCurrentPercentInt() >= 95) {
            if (cw::rng::flip()) {
                log::info("Gambler lost the bet!");

                cw::sfx::play(sfx::file::pop);
                Notification::create("Unlucky!", NotificationIcon::Error)->show();

                m_player1->reversePlayer(nullptr);
                m_player2->reversePlayer(nullptr);

                m_player1->boostPlayer(cw::rng::get(12.5f, 8.75f) * (m_player1->m_isUpsideDown ? -1.0f : 1.0f));
                m_player2->boostPlayer(cw::rng::get(12.5f, 8.75f) * (m_player2->m_isUpsideDown ? -1.0f : 1.0f));
            } else {
                log::info("Gambler won the bet! instant win.");

                cw::sfx::play(sfx::file::good);
                Notification::create("You got lucky this time...", NotificationIcon::Success)->show();

                levelComplete();
            };

            unschedule(schedule_selector(GamblerPlayLayer::gamblerCheck));
        };
    }
};

HORRIBLE_TOGGLE_MODIFY(PlayLayer, GamblerPlayLayer);