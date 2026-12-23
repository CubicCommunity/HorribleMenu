#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>

#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "gravity"

static auto const o = Option::create(THIS_ID)
                          ->setName("Randomize Gravity")
                          ->setDescription("Every time you jump in a level, gravity force will increase or decrease randomly.\n<cl>suggested by NJAgain</c>")
                          ->setCategory(category::randoms)
                          ->setSillyTier(SillyTier::Low)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(GravityPlayerObject, PlayerObject) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        bool m_isOnSlope = false;
        bool m_wasOnSlope = false;
    };

    void updateJump(float p0) {
        if (!m_gameLayer) return PlayerObject::updateJump(p0);

        auto f = m_fields.self();

        auto newGrav = std::round(cw::rng::pc() * (2.5f) * 100.0f) / 100.0f;
        auto onGrnd = m_isOnGround || m_touchingGround || m_landedSinceFlip || m_wasTouchingGround;

        // Only set gravity if on flat ground (not on a slope) and not rotating
        if (onGrnd && !m_isRotating && !f->m_isOnSlope && !f->m_wasOnSlope) {
            m_gravityMod = newGrav;
            log::trace("set gravity to x{} (flat ground)", newGrav);
        };

        PlayerObject::updateJump(p0);
    }
};