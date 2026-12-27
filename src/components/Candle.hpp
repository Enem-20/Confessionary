#pragma once

namespace Gameplay::Components {
struct Candle {
    static const Candle defaults;
    float brightness{defaults.brightness};
    int seed{};
    float x{}, y{defaults.y};
    bool enabled{defaults.enabled};
};
}
