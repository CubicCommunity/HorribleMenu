#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>

#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "timewarp_jump"

static auto const o = Option::create(THIS_ID)
                          ->setName("Timewarp Jump")
                          ->setDescription("When you jump, there's a chance time will briefly slow down or speed up.\n<cl>suggested by KGplayerA</c>")
                          ->setCategory(category::randoms)
                          ->setSillyTier(SillyTier::Medium)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(TimewarpJumpGJBaseGameLayer, GJBaseGameLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    void handleButton(bool down, int button, bool isPlayer1) {
        if (button == 1 && !down) {
            auto warpFactor = cw::rng::get(2.0f, 0.75f);

            log::debug("applying time warp factor {}", warpFactor);
            updateTimeWarp(warpFactor);
        };

        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};