#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>

#include <Geode/modify/GJBaseGameLayer.hpp>

#include <Geode/binding/LevelTools.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "fake_crash"

static auto const o = Option::create(THIS_ID)
                          ->setName("Random Fake Crash")
                          ->setDescription("While playing a level, there's a chance your game will fake a crash.\n<cl>suggested by Timered</c>")
                          ->setCategory(category::randoms)
                          ->setSillyTier(SillyTier::Medium)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(FakeCrashGJBaseGameLayer, GJBaseGameLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        uint8_t chance = options::getChance(THIS_ID);

        float lastTimeWarp = LevelTools::getLastTimewarp();

        bool inFakeCrash = false;
        float fakeCrashStartTime = 0.0f;
    };

    bool init() {
        if (!GJBaseGameLayer::init()) return false;

        schedule(schedule_selector(FakeCrashGJBaseGameLayer::scheduler), 0.125f);

        return true;
    }

    void scheduler(float) {
        auto f = m_fields.self();

        if (cw::rng::flip() && !f->inFakeCrash) {
            log::debug("Faking crash");
            f->lastTimeWarp = LevelTools::getLastTimewarp();

            updateTimeWarp(0.0f);

            f->inFakeCrash = true;
            f->fakeCrashStartTime = m_gameState.m_currentProgress;
        };

        if (f->inFakeCrash) {
            if ((m_gameState.m_currentProgress - f->fakeCrashStartTime) >= 5.0f) {
                log::debug("Reverting timewarp to: {}", f->lastTimeWarp);

                updateTimeWarp(f->lastTimeWarp);
                f->inFakeCrash = false;
            };
        };
    }
};