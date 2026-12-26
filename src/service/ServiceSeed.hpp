#pragma once

#include <chrono>

namespace Gameplay {
struct ServiceSeed {
    unsigned operator()(unsigned owner) const {
        return unsigned(std::chrono::steady_clock::now().time_since_epoch().count()) + owner + 37;
    }
};
}
