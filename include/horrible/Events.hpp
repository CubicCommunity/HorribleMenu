#pragma once

#include "Option.hpp"

#include <Geode/ui/Popup.hpp>

#include <Geode/loader/Event.hpp>

#include <Geode/utils/cocos.hpp>
#include <Geode/utils/function.hpp>

namespace cs::brkd::horrible {
    // Event for option toggles
    class OptionEvent final : public geode::GlobalEvent<OptionEvent, bool(std::string_view, OptionSave), bool(OptionSave), std::string> {
    public:
        using GlobalEvent::GlobalEvent;
    };

    // Event for cheat detection
    struct OptionCheatingEvent final : geode::Event<OptionCheatingEvent, bool(bool)> {
        using Event::Event;
    };

    // Event for listening to the user open the menu
    struct MenuEvent final : geode::Event<MenuEvent, bool(geode::Ref<geode::Popup>, bool)> {
        using Event::Event;
    };

    inline geode::ListenerHandle* listenForHorribleOptionChanges(std::string id, geode::CopyableFunction<void(OptionSave)>&& callback) {
        return OptionEvent(std::move(id)).listen(std::move(callback)).leak();
    }

    inline geode::ListenerHandle* listenForAllHorribleOptionChanges(geode::CopyableFunction<void(std::string_view, OptionSave)>&& callback) {
        return OptionEvent().listen(std::move(callback)).leak();
    }
};