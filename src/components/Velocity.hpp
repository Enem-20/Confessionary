#pragma once

namespace Gameplay::Components {
struct Velocity {
    static constexpr char editorGroup[] = "Player & Motion";
    float x{}, y{}, z{};
};
}
