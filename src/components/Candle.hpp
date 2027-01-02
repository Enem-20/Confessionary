#pragma once

namespace Gameplay::Components {
struct Candle {
    static constexpr char editorGroup[] = "Lighting";
    static const Candle defaults;
    float brightness{defaults.brightness};
    int seed{};
    float x{}, y{defaults.y};
    bool enabled{defaults.enabled};
};
}
