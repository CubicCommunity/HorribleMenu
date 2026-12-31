#pragma once

#include <hm.h>

#include <rhatt/base/Singleton.hpp>

#include <Geode/loader/Mod.hpp>

// Quick utility methods for Horrible Menu
namespace cs::brkd::horrible {
    namespace mods {
        inline bool isImagePlus() {
            return geode::Loader::get()->isModLoaded("prevter.imageplus");
        }
    };

    // For convenience
    namespace sfx {
        namespace file {
            inline constexpr auto pop = "chest07.ogg";
            inline constexpr auto good = "crystal01.ogg";
            inline constexpr auto bad = "explode_11.ogg";

            inline constexpr auto click = "chestClick.ogg";
            inline constexpr auto count = "counter003.ogg";
        };
    };

    namespace json = matjson;  // Shortcut for `matjson`
    namespace fs = asp::fs;    // Shortcut for `asp::fs`

    // For convenience
    namespace setting {
        inline constexpr auto SafeMode = "safe-mode";
        inline constexpr auto DynamicSafeMode = "dyn-safe-mode";
        inline constexpr auto FloatingBtn = "floating-btn";
    };

    // Default option categories
    namespace category {
        inline constexpr auto playerlife = "Player Life";
        inline constexpr auto jumpscares = "Jumpscares";
        inline constexpr auto mechanics = "Mechanics";
        inline constexpr auto randoms = "Randoms";
        inline constexpr auto chances = "Chances";
        inline constexpr auto obstructive = "Obstructive";
        inline constexpr auto misc = "Misc";
    };

    class CreditManager final : cw::base::Singleton<CreditManager> {
        geode::utils::StringMap<std::string> m_credits;

    public:
        void setCredit(std::string id, std::string text);
        std::optional<geode::ZStringView> getCredit(std::string_view);
    };
};