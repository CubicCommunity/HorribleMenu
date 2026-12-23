#pragma once

#include <Geode/ui/Popup.hpp>

namespace cs::brkd::horrible {
    class MenuSafeModePopup final : public geode::Popup {
    protected:
        bool init() override;

    public:
        static MenuSafeModePopup* create();
    };
};