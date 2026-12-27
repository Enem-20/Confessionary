#pragma once

namespace Gameplay::Components {
struct TraceSite {
    int kind{};
    float x{}, y{};
    bool wall{};
};
}
