#pragma once
#include "View.hpp"
#include "Config.hpp"

namespace core {

/** AppContext - the handful of app-wide objects every controller needs. */
struct AppContext {
    View& view;
    Config& config;
};

} // namespace core
