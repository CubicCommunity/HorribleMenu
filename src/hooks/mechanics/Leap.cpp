#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/ui/anchor.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/sfx.hpp>
#include <rhatt/util/colors.hpp>

#include <cue/Util.hpp>

#include <Geode/ui/ProgressBar.hpp>

#include <Geode/modify/GJBaseGameLayer.hpp>

#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/UILayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "leap"

static auto const o = Option::create(THIS_ID)
                          ->setName("Charged Leap")
                          ->setDescription("While you're a ground-based game mode, you'll be forced to charge up every jump you make. The higher the charge, the further upwards and forwards you'll be boosted.\n<cl>created by Cheeseworks</c>")
                          ->setCategory(category::mechanics)
                          ->setSillyTier(SillyTier::High)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(LeapGJBaseGameLayer, GJBaseGameLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        float charge = 0.0f;
        float speed = 0.0f;

        Ref<ProgressBar> chargeMeter = nullptr;
    };

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        auto f = m_fields.self();

        if (!on) {
            cue::resetNode(f->chargeMeter);

            unschedule(schedule_selector(LeapGJBaseGameLayer::chargeUp));
            unschedule(schedule_selector(LeapGJBaseGameLayer::decharge));

            f->charge = 0.0f;

            m_player1->m_playerSpeed = f->speed;
            m_player2->m_playerSpeed = f->speed;

            return;
        };

        f->speed = m_player1->m_playerSpeed;

        if (auto pl = PlayLayer::get(); pl && !f->chargeMeter) {
            f->chargeMeter = ProgressBar::create();
            f->chargeMeter->setID("charge-meter"_spr);
            f->chargeMeter->setFillColor(cw::colors::red);
            f->chargeMeter->setAnchorPoint(cw::anchor::center);
            f->chargeMeter->setPosition({ pl->m_uiLayer->getScaledContentWidth() / 2.0f, 25.0f });
            f->chargeMeter->setScale(0.625f);

            pl->m_uiLayer->addChild(f->chargeMeter, CW_HIGHEST_Z);

            f->chargeMeter->updateProgress(0.0f);
            f->chargeMeter->setVisible(false);
        };
    }

    bool init() {
        if (!GJBaseGameLayer::init()) return false;

        queueInMainThread([self = WeakRef(this)]() {
            if (auto s = self.lock()) s->HORRIBLE_SETUP_INTERFACE_FUNC_NAME();
        });

        return true;
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        if (button != 1 || !isGroundMode(isPlayer1 ? m_player1 : m_player2)) return GJBaseGameLayer::handleButton(down, button, isPlayer1);

        auto f = m_fields.self();

        if (down) {
            f->charge = 0.0f;

            schedule(schedule_selector(LeapGJBaseGameLayer::chargeUp), 0.1f);
            if (f->chargeMeter) f->chargeMeter->setVisible(true);
        } else {
            unschedule(schedule_selector(LeapGJBaseGameLayer::chargeUp));
            unschedule(schedule_selector(LeapGJBaseGameLayer::decharge));

            m_player1->m_playerSpeed = f->speed;
            m_player2->m_playerSpeed = f->speed;

            if (f->chargeMeter) {
                f->chargeMeter->setVisible(false);
                f->chargeMeter->updateProgress(0.0f);
            };

            if (f->charge <= 0.0f) return;

            f->speed = m_player1->m_playerSpeed;  // cba to check p2

            auto pct = f->charge / 100.0f;

            auto newSpeed = (f->speed * 2.5f) * pct;
            auto boostHeight = 16.25f * pct;

            m_player1->m_playerSpeed = newSpeed;
            m_player2->m_playerSpeed = newSpeed;

            if (onGround(m_player1)) m_player1->boostPlayer(boostHeight * (m_player1->m_isUpsideDown ? -1.0f : 1.0f));
            if (onGround(m_player2)) m_player2->boostPlayer(boostHeight * (m_player2->m_isUpsideDown ? -1.0f : 1.0f));

            GJBaseGameLayer::handleButton(true, button, isPlayer1);

            if (f->charge >= 100.0f) cw::sfx::play(sfx::file::pop);

            schedule(schedule_selector(LeapGJBaseGameLayer::decharge));

            f->charge = 0.0f;

            GJBaseGameLayer::handleButton(false, button, isPlayer1);
        };
    }

    void chargeUp(float dt) {
        auto f = m_fields.self();

        if (m_playerDied) {
            f->charge = 0.0f;

            if (f->chargeMeter) {
                f->chargeMeter->setVisible(false);
                f->chargeMeter->updateProgress(0.0f);
            };

            setOnGround(m_player1, true);
            setOnGround(m_player2, true);

            handleButton(false, 1, true);

            unschedule(schedule_selector(LeapGJBaseGameLayer::chargeUp));
        };

        f->charge += 20.0f;

        if (f->chargeMeter) {
            f->chargeMeter->updateProgress(f->charge);
            f->chargeMeter->setFillColor(cw::colors::fadeColor(f->charge));
        };

        if (f->charge >= 100.0f) {
            f->charge = 100.0f;
            unschedule(schedule_selector(LeapGJBaseGameLayer::chargeUp));
        };
    }

    void decharge(float dt) {
        auto f = m_fields.self();

        if (m_playerDied) {
            f->charge = 0.0f;

            m_player1->m_playerSpeed = f->speed;
            m_player2->m_playerSpeed = f->speed;

            if (f->chargeMeter) {
                f->chargeMeter->setVisible(false);
                f->chargeMeter->updateProgress(0.0f);
            };

            setOnGround(m_player1, true);
            setOnGround(m_player2, true);

            unschedule(schedule_selector(LeapGJBaseGameLayer::decharge));
        };

        auto speedFt = dt * 1.5f;

        m_player1->m_playerSpeed -= speedFt;
        m_player2->m_playerSpeed -= speedFt;

        if (m_player1->m_playerSpeed <= f->speed) m_player1->m_playerSpeed = f->speed;
        if (m_player2->m_playerSpeed <= f->speed) m_player2->m_playerSpeed = f->speed;

        if ((m_player1->m_playerSpeed == f->speed) && (m_player2->m_playerSpeed == f->speed)) unschedule(schedule_selector(LeapGJBaseGameLayer::decharge));
    }

    bool isGroundMode(PlayerObject* player) const noexcept {
        if (player) return player->m_isRobot || (!player->m_isShip && !player->m_isBall && !player->m_isBird && !player->m_isDart && !player->m_isRobot && !player->m_isSpider && !player->m_isSwing);
        return false;
    }

    bool onGround(PlayerObject* player) const noexcept {
        if (player) return player->m_isOnGround && player->m_touchingGround && player->m_landedSinceFlip && player->m_wasTouchingGround;
        return false;
    }

    void setOnGround(PlayerObject* player, bool onGround) {
        player->m_isOnGround = onGround;
        player->m_touchingGround = onGround;
        player->m_landedSinceFlip = onGround;
        player->m_wasTouchingGround = onGround;
    }
};

$on_mod(Loaded) {
    listenForHorribleOptionChanges(
        THIS_ID,
        [](OptionSave data) {
            if (auto gjbgl = GJBaseGameLayer::get()) modify_cast<LeapGJBaseGameLayer*>(gjbgl)->HORRIBLE_SETUP_INTERFACE_FUNC_NAME(data.enabled);
        }
    );
}