#pragma once

#include <horrible/Option.hpp>

namespace cs::brkd::horrible::ext::eclipsemenu {
    void registerOpt(SharedOption option);

    void toggleOpt(std::string_view id, bool enable);
};