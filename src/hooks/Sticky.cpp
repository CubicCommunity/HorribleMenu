#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/colors.hpp>

#include <cue/Util.hpp>

#include <Geode/modify/PlayerObject.hpp>

#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/UILayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "sticky"

static auto const o = Option::create(THIS_ID)
                          ->setName("Sticky Grounds")
                          ->setDescription("When your character lands on an object, it may stay stuck on its surface until you jump again.\n<cl>created by Cheeseworks</c>")
                          ->setCategory(category::misc)
                          ->setSillyTier(SillyTier::Medium)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(StickyPlayerObject, PlayerObject) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        uint8_t chance = options::getChance(THIS_ID);

        float defSpeed = 0.0f;

        Label* clickLabel = nullptr;

        bool onGround = true;
    };

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        auto f = m_fields.self();

        if (!on) {
            cue::resetNode(f->clickLabel);

            m_playerSpeed = f->defSpeed;

            return;
        };

        if (auto pl = PlayLayer::get(); pl && !f->clickLabel && !m_isSecondPlayer) {
            f->clickLabel = Label::create("Press again to un-stick!", cw::font::big);
            f->clickLabel->setID("sticky-alert"_spr);
            f->clickLabel->setScale(0.625f);
            f->clickLabel->setAlignment(Label::Alignment::Center);
            f->clickLabel->setAnchorPoint({ 0.5, 0 });
            f->clickLabel->setPosition({ pl->getScaledContentWidth() / 2.0f, 25.0f });
            f->clickLabel->setVisible(m_playerSpeed <= 0.0f);

            auto seq = CCSequence::create(
                CCCallFuncN::create(this, callfuncN_selector(StickyPlayerObject::stickyCol1)),
                CCDelayTime::create(0.125f),
                CCCallFuncN::create(this, callfuncN_selector(StickyPlayerObject::stickyCol2)),
                CCDelayTime::create(0.125f),
                nullptr
            );

            pl->m_uiLayer->addChild(f->clickLabel, CW_HIGHEST_Z);
            f->clickLabel->runAction(CCRepeatForever::create(seq));
        };
    }

    bool init(int player, int ship, GJBaseGameLayer* gameLayer, CCLayer* layer, bool playLayer) {
        if (!PlayerObject::init(player, ship, gameLayer, layer, playLayer)) return false;

        if (playLayer) {
            m_fields->onGround = checkGround();

            HORRIBLE_SETUP_INTERFACE_FUNC_NAME();
        };

        return true;
    }

    void stickyCol1(CCNode* sender) {
        if (auto label = typeinfo_cast<Label*>(sender)) label->setColor(cw::colors::yellow);
    }

    void stickyCol2(CCNode* sender) {
        if (auto label = typeinfo_cast<Label*>(sender)) label->setColor(cw::colors::white);
    }

    bool checkGround() noexcept {
        log::trace("1: {} 2: {} 3: {} 4: {}", m_isOnGround ? "y" : "n", m_touchingGround ? "y" : "n", m_landedSinceFlip ? "y" : "n", m_wasTouchingGround ? "y" : "n");
        return m_isOnGround && m_touchingGround && m_landedSinceFlip && m_wasTouchingGround;
    }

    void hitGround(GameObject* object, bool notFlipped) {
        if (!m_gameLayer) return PlayerObject::hitGround(object, notFlipped);

        auto f = m_fields.self();

        auto wasOnGround = f->onGround;
        PlayerObject::hitGround(object, notFlipped);
        auto nowOnGround = checkGround();

        if (m_hasEverJumped) {
            if (nowOnGround && !wasOnGround) {
                if (cw::rng::fast() < f->chance) {
                    f->defSpeed = m_playerSpeed;
                    m_playerSpeed = 0.0f;

                    if (f->clickLabel) f->clickLabel->setVisible(true);
                };
            };

            f->onGround = nowOnGround;
        };
    }

    bool pushButton(PlayerButton button) {
        if (!PlayerObject::pushButton(button)) return false;

        auto f = m_fields.self();

        if (m_playerSpeed <= 0.0f && f->onGround) {
            m_playerSpeed = f->defSpeed;
            if (f->clickLabel) f->clickLabel->setVisible(false);
        };

        f->onGround = checkGround();

        return true;
    }
};

$on_mod(Loaded) {
    listenForHorribleOptionChanges(
        THIS_ID,
        [](OptionSave data) {
            if (auto pl = PlayLayer::get()) modify_cast<StickyPlayerObject*>(pl->m_player1)->HORRIBLE_SETUP_INTERFACE_FUNC_NAME(data.enabled);
        }
    );
}