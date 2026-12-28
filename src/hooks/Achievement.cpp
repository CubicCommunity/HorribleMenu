#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/sfx.hpp>

#include <Geode/modify/CCMenuItem.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "achieve"

static auto const o = Option::create(THIS_ID)
                          ->setName("Random Achievements")
                          ->setDescription("Randomly play the achievement sound when clicking buttons.\n<cl>suggested by Cheeseworks</c>")
                          ->setCategory(category::misc)
                          ->setSillyTier(SillyTier::Low)
                          ->autoRegister();

class $modify(AchievementCCMenuItem, CCMenuItem) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        uint8_t chance = options::getChance(THIS_ID);
    };

    void activate() {
        CCMenuItem::activate();

        // @geode-ignore(unknown-resource)
        if (cw::rng::chance(m_fields->chance)) cw::sfx::play("achievement_01.ogg");
    }
};