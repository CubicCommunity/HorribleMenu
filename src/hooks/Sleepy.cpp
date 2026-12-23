#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>

#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "sleepy"

static auto const o = Option::create(THIS_ID)
                          ->setName("Sleepy Player")
                          ->setDescription("Your character will occasionally fall asleep while playing.\n<cl>suggested by this_guy_yt</c>")
                          ->setCategory(category::misc)
                          ->setSillyTier(SillyTier::Medium)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(SleepyPlayerObject, PlayerObject) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        uint8_t chance = options::getChance(THIS_ID);

        bool m_sleepy = false;  // decelerating-to-zero stage
        bool m_waking = false;  // 5s buffer stage (cannot be re-slept)

        float m_defSpeed = 0.0f;  // original speed captured at sleep start
    };

    bool init(int player, int ship, GJBaseGameLayer* gameLayer, CCLayer* layer, bool playLayer) {
        if (!PlayerObject::init(player, ship, gameLayer, layer, playLayer)) return false;

        if (playLayer) scheduleOnce(schedule_selector(SleepyPlayerObject::asleep), cw::rng::get(30.0f, 5.0f) * cw::rng::chanceToDelayPct(m_fields->chance));

        return true;
    }

    void startSleepTimer(float) {
        scheduleOnce(schedule_selector(SleepyPlayerObject::wakeUpSchedule), cw::rng::get(15.0f, 3.0f) * cw::rng::chanceToDelayPct(m_fields->chance));
    }

    void wakeUpSchedule(float) {
        log::debug("Waking the player up");

        auto f = m_fields.self();

        f->m_sleepy = false;
        f->m_waking = true;

        m_playerSpeed = f->m_defSpeed;  // snap back to original speed

        scheduleOnce(schedule_selector(SleepyPlayerObject::fullyWakeUpSchedule), 5.0f);
    }

    // schedule wrapper for fullyWakeUp
    void fullyWakeUpSchedule(float) {
        m_fields->m_waking = false;
    }

    bool pushButton(PlayerButton p0) {
        // no jumping while m_sleepy
        if (m_fields->m_sleepy) return false;
        return PlayerObject::pushButton(p0);
    }

    void asleep(float) {
        auto f = m_fields.self();

        // player sleepy if not already in any stage
        auto onGround = m_isOnGround || m_touchingGround || m_landedSinceFlip || m_wasTouchingGround;
        if (!f->m_sleepy && !f->m_waking && onGround) {
            log::debug("Making the player sleepy");

            f->m_defSpeed = m_playerSpeed;  // capture original speed
            f->m_sleepy = true;

            scheduleOnce(schedule_selector(SleepyPlayerObject::startSleepTimer), 0.25f);

            // go to sleep, go to sleep, sweet little baby go to sleep
            schedule(schedule_selector(SleepyPlayerObject::fallAsleep), 0.125f);
        };
    }

    void fallAsleep(float dt) {
        auto f = m_fields.self();

        // decelerate to 0 speed
        if (f->m_sleepy) {
            auto decelRate = f->m_defSpeed / 5.0f;  // decel to 0 in 5s
            m_playerSpeed -= decelRate * dt;

            if (m_playerSpeed <= 0.0f) {
                m_playerSpeed = 0.0f;
                unschedule(schedule_selector(SleepyPlayerObject::fallAsleep));
            };
        };
    }
};