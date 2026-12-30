#include <hm.h>

#include <ranges>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>
#include <util/Jumpscares.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/strings.hpp>

#include <Geode/ui/Notification.hpp>

#include <Geode/modify/PlayLayer.hpp>

#include <Geode/binding/PlayerObject.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

// concentrating all jumpscare options into this one file cuz we don't want em to interfere with each other through their own hooks

#define THIS_ID_GRIEF "grief"
#define THIS_ID_CONGREG "congregation"
#define THIS_ID_TIDAL "tidal_wave"

static auto const oGrief = Option::create(THIS_ID_GRIEF)
                               ->setName("Get Back on Grief")
                               ->setDescription("A chance of forcing you to play Grief when you die in a level.\n<cl>suggested by Sweep</c>")
                               ->setCategory(category::jumpscares)
                               ->setSillyTier(SillyTier::High)
                               ->setOnline(true)
                               ->autoRegister();

static auto const oCongreg = Option::create(THIS_ID_CONGREG)
                                 ->setName("Congregation Jumpscare")
                                 ->setDescription("A chance of forcing you to play Congregation when you die in a level.\n<cl>suggested by StaticGD</c>")
                                 ->setCategory(category::jumpscares)
                                 ->setSillyTier(SillyTier::High)
                                 ->setOnline(true)
                                 ->autoRegister();

static auto const oTidal = Option::create(THIS_ID_TIDAL)
                               ->setName("'Tidal Wave' Jumpscare!")
                               ->setDescription("A chance of forcing you to play the level 'Tidal Wave' when you die in a level. The level called 'Tidal Wave'. That one.\n<cl>suggested by liliam25</c>")
                               ->setCategory(category::jumpscares)
                               ->setSillyTier(SillyTier::Medium)
                               ->setOnline(true)
                               ->autoRegister();

static StringSet g_jsSet;
static std::vector<std::weak_ptr<Hook>> g_jsHooks;

namespace hm::feat::js {
    static constexpr auto getLevelInfo(std::string_view id) noexcept {
        if (id == THIS_ID_GRIEF) return HORRIBLE_JUMPSCARES_GRIEF;
        if (id == THIS_ID_CONGREG) return HORRIBLE_JUMPSCARES_CONGREG;
        if (id == THIS_ID_TIDAL) return HORRIBLE_JUMPSCARES_TIDAL;

        return HORRIBLE_JUMPSCARES_GRIEF;
    }

    static void toggleHooks(bool on) {
        log::trace("Toggling all jumpscare hooks {}", cw::str::isOnOff(on));

        for (auto& hook : g_jsHooks) {
            if (auto h = hook.lock()) (void)h->toggle(on);
        };
    }

    static void toggleOption(ZStringView id, bool on) {
        auto size = g_jsSet.size();

        if (on) g_jsSet.insert(id);

        if (!on) {
            if (auto const it = g_jsSet.find(id); it != g_jsSet.end()) g_jsSet.erase(it);
        };

        if (size == 0 && g_jsSet.size() > 0) toggleHooks(true);
        if (size > 0 && g_jsSet.size() == 0) toggleHooks(false);
    }
};

$on_mod(Loaded) {
    hm::feat::js::toggleOption(THIS_ID_GRIEF, options::isEnabled(THIS_ID_GRIEF));
    hm::feat::js::toggleOption(THIS_ID_CONGREG, options::isEnabled(THIS_ID_CONGREG));
    hm::feat::js::toggleOption(THIS_ID_TIDAL, options::isEnabled(THIS_ID_TIDAL));

    listenForHorribleOptionChanges(
        THIS_ID_GRIEF,
        [](OptionSave data) {
            hm::feat::js::toggleOption(THIS_ID_GRIEF, data.enabled);
        }
    );

    listenForHorribleOptionChanges(
        THIS_ID_CONGREG,
        [](OptionSave data) {
            hm::feat::js::toggleOption(THIS_ID_CONGREG, data.enabled);
        }
    );

    listenForHorribleOptionChanges(
        THIS_ID_TIDAL,
        [](OptionSave data) {
            hm::feat::js::toggleOption(THIS_ID_TIDAL, data.enabled);
        }
    );
}

static void tryJumpscare() {
    for (auto const& js : g_jsSet) {
        if (cw::rng::fast() <= options::getChance(js)) {
            auto const level = hm::feat::js::getLevelInfo(js);

            log::debug("jumpscare for {} triggered!", level);
            return jumpscares::switchLevel(level, false, [level](auto) {
                if (level == HORRIBLE_JUMPSCARES_TIDAL) Notification::create("Wait, this isn't Tidal Wave...")->show();
            });
        };
    };
}

class $modify(ForceLevelsPlayLayer, PlayLayer) {
    static void onModify(auto& self) {  // should auto disable when no jumpscare options are on
        StringMap<std::shared_ptr<Hook>> const& hooks = self.m_hooks;

        for (auto const& hook : hooks | std::views::values) {
            hook->setAutoEnable(g_jsSet.size() > 0);
            g_jsHooks.push_back(hook);
        };
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);

        if (object == m_anticheatSpike && !player->m_isDead) return;

        tryJumpscare();
    }
};