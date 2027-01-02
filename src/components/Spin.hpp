#pragma once

namespace Gameplay::Components {
struct Spin {
    static constexpr char editorGroup[] = "Player & Motion";
    static const Spin defaults;
    float x{}, y{defaults.y}, z{};
};
}
