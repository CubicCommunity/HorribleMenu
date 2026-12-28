#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/ui/anchor.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/colors.hpp>

#include <cue/Util.hpp>

#include <Geode/ui/ProgressBar.hpp>

#include <Geode/modify/GJBaseGameLayer.hpp>

#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/UILayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "velocity"

static auto const o = Option::create(THIS_ID)
                          ->setName("Powering Velocity")
                          ->setDescription("Your movement speed gradually decreases the longer you go without pressing your jump button. Hold it to recover your speed.\n<cl>created by Cheeseworks</c>")
                          ->setCategory(category::mechanics)
                          ->setSillyTier(SillyTier::High)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(VelocityGJBaseGameLayer, GJBaseGameLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        float speed = 0.0f;

        Ref<ProgressBar> speedMeter = nullptr;
        Ref<Label> speedMeterLabel = nullptr;
    };

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        auto f = m_fields.self();

        if (!on) {
            cue::resetNode(f->speedMeter);
            cue::resetNode(f->speedMeterLabel);

            unschedule(schedule_selector(VelocityGJBaseGameLayer::increaseSpeed));
            unschedule(schedule_selector(VelocityGJBaseGameLayer::updateSpeed));

            m_player1->m_playerSpeed = f->speed;
            m_player2->m_playerSpeed = f->speed;

            return;
        };

        f->speed = m_player1->m_playerSpeed * 2.5f;
        m_player1->m_playerSpeed = f->speed / 2.0f;

        if (auto pl = PlayLayer::get(); pl) {
            if (!f->speedMeterLabel) {
                f->speedMeterLabel = Label::create("Speed", cw::font::big);
                f->speedMeterLabel->setScale(0.375f);
                f->speedMeterLabel->setColor(cw::colors::gold);
                f->speedMeterLabel->setAnchorPoint(cw::anchor::center);
                f->speedMeterLabel->setPosition({ pl->m_uiLayer->getScaledContentWidth() / 2.0f, 37.5f });

                pl->m_uiLayer->addChild(f->speedMeterLabel, CW_HIGHEST_Z);
            };

            if (!f->speedMeter) {
                f->speedMeter = ProgressBar::create();
                f->speedMeter->setID("speed-meter"_spr);
                f->speedMeter->setFillColor(cw::colors::gold);
                f->speedMeter->setAnchorPoint(cw::anchor::center);
                f->speedMeter->setPosition({ f->speedMeterLabel->getPositionX(), f->speedMeterLabel->getPositionY() - 12.5f });
                f->speedMeter->setScale(0.875f);

                pl->m_uiLayer->addChild(f->speedMeter, CW_HIGHEST_Z);

                f->speedMeter->updateProgress(50.0f);
            };
        };
    }

    bool init() {
        if (!GJBaseGameLayer::init()) return false;

        // gjbgl doesnt init everything instantly
        queueInMainThread([self = WeakRef(this)]() {
            if (auto s = self.lock()) s->HORRIBLE_SETUP_INTERFACE_FUNC_NAME();
        });

        return true;
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        if (button == 1) {
            unschedule(down ? schedule_selector(VelocityGJBaseGameLayer::updateSpeed) : schedule_selector(VelocityGJBaseGameLayer::increaseSpeed));
            schedule(down ? schedule_selector(VelocityGJBaseGameLayer::increaseSpeed) : schedule_selector(VelocityGJBaseGameLayer::updateSpeed));
        };
    }

    void resetPlayer() {
        GJBaseGameLayer::resetPlayer();

        auto f = m_fields.self();

        if (f->speed > 0.0f) {
            m_player1->m_playerSpeed = f->speed / 2.0f;
            m_player2->m_playerSpeed = f->speed / 2.0f;
        };

        if (f->speedMeter) f->speedMeter->updateProgress(50.0f);
    }

    void increaseSpeed(float dt) {
        if (m_playerDied) return;

        auto f = m_fields.self();

        auto speedFt = dt * 0.375f;
        if (m_player1->m_playerSpeed < f->speed) m_player1->m_playerSpeed += speedFt * (mustDecreaseRate(m_player1) ? 0.475f : 1.0f);
        if (m_player2->m_playerSpeed < f->speed) m_player2->m_playerSpeed += speedFt * (mustDecreaseRate(m_player2) ? 0.475f : 1.0f);

        if (f->speedMeter) f->speedMeter->updateProgress((m_player1->m_playerSpeed / f->speed) * 100.0f);
    }

    void updateSpeed(float dt) {
        if (m_playerDied) return;

        auto f = m_fields.self();

        if (m_player1->m_playerSpeed > f->speed) m_player1->m_playerSpeed = f->speed;
        if (m_player2->m_playerSpeed > f->speed) m_player2->m_playerSpeed = f->speed;

        auto speedFt = dt * 0.125f;
        if (m_player1->m_playerSpeed >= 0.125f) m_player1->m_playerSpeed -= speedFt;
        if (m_player2->m_playerSpeed >= 0.125f) m_player2->m_playerSpeed -= speedFt;

        if (f->speedMeter) f->speedMeter->updateProgress((m_player1->m_playerSpeed / f->speed) * 100.0f);
    }

    bool mustDecreaseRate(PlayerObject* player) const noexcept {
        if (player) return (player->m_isShip || player->m_isDart || player->m_isSwing) && !(player->m_isOnGround && player->m_touchingGround && player->m_landedSinceFlip && player->m_wasTouchingGround);
        return false;
    }
};

$on_mod(Loaded) {
    listenForHorribleOptionChanges(
        THIS_ID,
        [](OptionSave data) {
            if (auto gjbgl = GJBaseGameLayer::get()) modify_cast<VelocityGJBaseGameLayer*>(gjbgl)->HORRIBLE_SETUP_INTERFACE_FUNC_NAME(data.enabled);
        }
    );
}