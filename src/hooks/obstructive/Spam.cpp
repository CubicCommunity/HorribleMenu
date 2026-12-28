#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <util/ui/SpamChallenge.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/cursor.hpp>

#include <cue/Util.hpp>

#include <Geode/modify/PlayLayer.hpp>

#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/UILayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "spam"

static auto const o = Option::create(THIS_ID)
                          ->setName("Spam Challenge!")
                          ->setDescription("Sometimes mercilessly forces a challenge on you to spam an input sometimes while playing a level in Normal mode.\n<cl>created by Cheeseworks</c>")
                          ->setCategory(category::obstructive)
                          ->setSillyTier(SillyTier::High)
                          ->autoRegister();

class $modify(SpamPlayLayer, PlayLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        uint8_t chance = options::getChance(THIS_ID);

        Ref<SpamChallenge> currentSpam = nullptr;
    };

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        if (!on) {
            cue::resetNode(m_fields->currentSpam);

            unschedule(schedule_selector(SpamPlayLayer::doSpam));

            return;
        };

        nextSpam();
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        HORRIBLE_SETUP_INTERFACE_FUNC_NAME();
    }

    void resetLevelFromStart() {
        PlayLayer::resetLevelFromStart();
        cue::resetNode(m_fields->currentSpam);
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        cue::resetNode(m_fields->currentSpam);
    }

    void togglePracticeMode(bool practiceMode) {
        PlayLayer::togglePracticeMode(practiceMode);

        cue::resetNode(m_fields->currentSpam);
        nextSpam();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);

        if (player->m_isDead) {
            cue::resetNode(m_fields->currentSpam);
            nextSpam();
        };
    }

    void nextSpam() {
        log::trace("scheduling spam challenge");

        unschedule(schedule_selector(SpamPlayLayer::doSpam));
        if (!m_hasCompletedLevel) scheduleOnce(schedule_selector(SpamPlayLayer::doSpam), cw::rng::get(30.0f, 5.0f) * cw::rng::chanceToDelayPct(m_fields->chance));
    }

    void doSpam(float) {
        auto f = m_fields.self();

        if (options::isEnabled(THIS_ID) && !f->currentSpam && !m_isPracticeMode && !m_hasCompletedLevel && !m_playerDied) {
            log::debug("Showing spam challenge");

            if (auto spam = SpamChallenge::create()) {
                auto f = m_fields.self();

                // handle correct/wrong answer
                spam->setCallback([this](bool success) {
                    if (!success) resetLevelFromStart();
                    nextSpam();

                    cw::cursor::hide();

                    cue::resetNode(m_fields->currentSpam);
                });

                m_uiLayer->addChild(spam, CW_HIGHEST_Z);
                f->currentSpam = spam;

                cw::cursor::show();
            };
        };

        queueInMainThread([self = WeakRef(this)]() {
            if (auto s = self.lock()) s->nextSpam();
        });
    }
};

HORRIBLE_TOGGLE_MODIFY(PlayLayer, SpamPlayLayer);