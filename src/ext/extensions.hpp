#pragma once

#include <horrible/Option.hpp>

namespace cs::brkd::horrible::ext {
    void registerOpt(SharedOption option);

    void setupInterface();

    void toggleOpt(std::string_view id, bool enable);
};