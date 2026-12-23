#pragma once

#include <Geode/utils/cocos.hpp>
#include <Geode/utils/function.hpp>

#include <Geode/binding/GJGameLevel.hpp>

namespace cs::brkd::horrible {
    namespace util {
        // Jumpscare level manager
        namespace jumpscares {
            using Callback = geode::CopyableFunction<void(geode::Ref<GJGameLevel>)>;

            void switchLevel(int level, bool dontCreateObjects, Callback&& callback = nullptr);
            void downloadLevel(int level, Callback&& callback);
        };
    };
};