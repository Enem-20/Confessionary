#pragma once

namespace Gameplay::Components {
struct Obstacle {
    static constexpr char editorGroup[] = "Scene";
    static const Obstacle defaults;
    float x{}, y{}, width{defaults.width}, height{defaults.height};
    bool capsule{};
};
}
