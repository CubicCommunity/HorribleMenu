#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <util/ui/TermsAndConditions.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/cursor.hpp>

#include <cue/Util.hpp>

#include <Geode/ui/Notification.hpp>

#include <Geode/modify/GJBaseGameLayer.hpp>

#include <Geode/binding/PlayLayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "terms_and_conditions"

static auto const o = Option::create(THIS_ID)
                          ->setName("Agree To Our Terms!")
                          ->setDescription("Whenever you try to jump, change gamemode, or interact with anything in the level, you must agree with the terms and conditions to continue playing.\n<cl>created by ArcticWoof</c>")
                          ->setCategory(category::obstructive)
                          ->setSillyTier(SillyTier::Medium)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(TOSGJBaseGameLayer, GJBaseGameLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        uint8_t chance = options::getChance(THIS_ID);

        Ref<TermsAndConditions> currentTos = nullptr;
    };

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        if (!on) cue::resetNode(m_fields->currentTos);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        if (!down || button != 1) return;

        auto f = m_fields.self();

        if (cw::rng::chance(f->chance)) {
            cue::resetNode(f->currentTos);

            if (auto popup = TermsAndConditions::create(
                    [this](bool accepted) {
                        cw::cursor::hide();
                        updateTimeWarp(1.0f);

                        if (!accepted) {
                            Notification::create("You declined our terms and conditions!", NotificationIcon::Error)->show();
                            if (auto pl = PlayLayer::get()) pl->resetLevelFromStart();
                        };
                    }
                )) {
                popup->show();
                f->currentTos = popup;

                cw::cursor::show();
            };
        };
    }
};

HORRIBLE_TOGGLE_MODIFY(GJBaseGameLayer, TOSGJBaseGameLayer);