#include <hm.h>

#include <ui/Menu.h>
#include <ui/MenuButton.h>

#include <ext/extensions.hpp>

#include <rhatt/ui/utils.hpp>

#include <rhatt/ui/nodes/KofiSetting.hpp>

#include <Geode/loader/ModEvent.hpp>
#include <Geode/loader/GameEvent.hpp>

#include <Geode/ui/Notification.hpp>

// #include <cheeseworks.moddevbranding/include/OptionalAPI.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

static bool LOADED_ONCE = false;

$on_mod(Loaded) {
    (void)Mod::get()->registerCustomSettingType("kofi", &cw::KofiSettingV3::parse);
}

$on_game(Loaded) {
    MenuButton::get();  // initialize the floating button

    listenForKeybindSettingPresses(
        "key-popup",
        [](auto, bool down, bool repeat, auto) {
            if (down && !repeat) menu::open();
        }
    );

    listenForSettingChanges<bool>(
        "floating-btn-level",
        [](bool value) {
            if (auto fb = MenuButton::get()) fb->setShowInLevel(value);
        }
    );

    listenForSettingChanges<bool>(
        "floating-btn-editor",
        [](bool value) {
            if (auto fb = MenuButton::get()) fb->setShowInEditor(value);
        }
    );

    listenForSettingChanges<float>(
        "floating-btn-scale",
        [](float value) {
            if (auto fb = MenuButton::get()) fb->setScale(value);
        }
    );

    listenForSettingChanges<uint8_t>(
        "floating-btn-opacity",
        [](uint8_t value) {
            if (auto fb = MenuButton::get()) fb->setOpacity(value);
        }
    );

    listenForSettingChanges<std::string>(
        "floating-btn-icon",
        [](std::string value) {
            if (auto fb = MenuButton::get()) fb->setButtonIcon(std::move(value));
        }
    );

    listenForSettingChanges<std::string>(
        "theme",
        [](std::string value) {
            if (auto fb = MenuButton::get()) fb->setTheme(std::move(value));
        }
    );

    listenForAllHorribleOptionChanges(
        [](std::string_view id, OptionSave data) {
            log::trace("Global options listener detected {} being {}, {}, {}", id, data.enabled ? "enabled" : "disabled", data.pin ? "pinned" : "unpinned", data.viewed ? "viewed" : "not viewed yet");
            ext::toggleOpt(id, data.enabled);
        }
    );

    ButtonSettingPressedEventV3(Mod::get(), "btn-popup")
        .listen([](std::string_view buttonKey) {
            menu::open();
        })
        .leak();

    ButtonSettingPressedEventV3(Mod::get(), "utils")
        .listen([](std::string_view buttonKey) {
            if (buttonKey == "copy-list") {
                StringBuffer list;

                for (auto const& [id, o] : OptionManager::get()->getAllOptions()) {
                    if (o->isEnabled()) list.append("{} | {}\n", o->isCheating() ? "!" : "+", id);
                };

                if (list.view().empty()) {
                    Notification::create("No options enabled", NotificationIcon::Error)->show();
                } else {
                    clipboard::write(list.c_str());
                    Notification::create("Copied list to clipboard", NotificationIcon::Success)->show();
                };
            } else if (buttonKey == "disable-cheats") {
                cw::showAlert(
                    "Disable All Cheats",
                    "Are you sure you want to <cr>disable all options marked as cheats</c>?",
                    "Cancel",
                    "Yes",
                    [](auto, bool ok) {
                        if (ok) {
                            for (auto const& [id, o] : OptionManager::get()->getAllOptions()) {
                                if (o->isCheating() && o->isEnabled()) o->disable();
                            };

                            Notification::create("Disabled all cheats", NotificationIcon::Success)->show();
                            if (Menu::get()) menu::open(true);
                        };
                    }
                );
            };
        })
        .leak();

    // (void)branding::registerBrand(GEODE_MOD_ID, "https://moddev.cheeseworks.gay/cdn/cubic_horriblemenu.webp", branding::Type::URL);

    LOADED_ONCE = true;

    ext::setupInterface();
}

$on_game(TexturesLoaded) {
    if (!LOADED_ONCE) return;  // trigger the button setup to match graphics quality !!!
    if (auto fb = MenuButton::get()) fb->setTheme(Mod::get()->getSettingValue<std::string>("theme"));
}

$on_game(TexturesUnloaded) {
    cue::resetNode(MenuButton::get());
}