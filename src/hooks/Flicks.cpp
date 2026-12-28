#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/sfx.hpp>

#include <Geode/ui/Notification.hpp>

#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "flick"

static auto const o = Option::create(THIS_ID)
                          ->setName("Flicks")
                          ->setDescription("Every time you respawn in a level, whether it be from the beginning or a checkpoint, one of your options get toggled on or off.\n<co>Careful! It might break some things...</c>\n<cl>suggested by scr33n_p4r45173</c>")
                          ->setCategory(category::misc)
                          ->setSillyTier(SillyTier::High)
                          ->setCheating(true)
                          ->autoRegister();

class $modify(FlicksPlayLayer, PlayLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        std::vector<SharedOption> options = options::getAll();

        bool firstTime = true;
    };

    void resetLevel() {
        PlayLayer::resetLevel();

        auto f = m_fields.self();

        if (f->firstTime) {
            f->firstTime = false;
            return;
        };

        if (f->options.empty()) return log::error("No options found for Flicks");

        auto o = f->options[cw::rng::get(f->options.size() - 1)];
        if (o->getID() == THIS_ID || !platformCompat(o->getSupportedPlatforms())) return Notification::create("Whoops! Missed an option!", NotificationIcon::Warning, 0.25f)->show();

        queueInMainThread([o]() {
            o->isEnabled() ? o->disable() : o->enable();
            log::warn("Flicked option {} {} due to flicks", o->getID(), cw::str::isOnOff(o->isEnabled()));

            cw::sfx::play(sfx::file::bad);
            Notification::create(fmt::format("Flicked {} ({}) {}", o->getName(), o->getCategory(), cw::str::isOnOff(o->isEnabled())), NotificationIcon::Warning, 0.5f)->show();
        });
    }

    bool platformCompat(std::unordered_set<Platform> const& plats) {
        for (auto const& p : plats) {
            if (p & GEODE_PLATFORM_TARGET) return true;
        };

        return false;
    }
};