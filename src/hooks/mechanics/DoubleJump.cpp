#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "double_jump"

static auto const o = Option::create(THIS_ID)
                          ->setName("Double-Jump")
                          ->setDescription("Allows your character to double-jump in a level.\n<cl>created by Cheeseworks</c>")
                          ->setCategory(category::mechanics)
                          ->setSillyTier(SillyTier::Low)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(DoubleJumpPlayerObject, PlayerObject) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        uint8_t jumps = 0;

        bool onGround = true;
    };

    bool pushButton(PlayerButton p0) {
        if (!m_gameLayer) return PlayerObject::pushButton(p0);

        auto f = m_fields.self();

        if (p0 == PlayerButton::Jump) {
            if (checkGround()) f->jumps = 0;
            if (!checkGround()) f->jumps++;
        };

        setOnGround(f->jumps < 2);

        return PlayerObject::pushButton(p0);
    }

    void hitGround(GameObject* object, bool notFlipped) {
        if (!m_gameLayer) return PlayerObject::hitGround(object, notFlipped);

        auto f = m_fields.self();

        auto wasOnGround = f->onGround;
        PlayerObject::hitGround(object, notFlipped);
        auto nowOnGround = checkGround();

        if (m_hasEverJumped) {
            if (nowOnGround && !wasOnGround) {
                f->jumps = 0;
                setOnGround(true);
            };

            f->onGround = nowOnGround;
        };
    }

    bool checkGround() noexcept {
        return m_isOnGround && m_touchingGround && m_landedSinceFlip && m_wasTouchingGround;
    }

    void setOnGround(bool onGround) {
        m_isOnGround = onGround;
        m_touchingGround = onGround;
        m_landedSinceFlip = onGround;
        m_wasTouchingGround = onGround;
    }
};