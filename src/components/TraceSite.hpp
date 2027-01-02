#pragma once

namespace Gameplay::Components {
struct TraceSite {
    static constexpr char editorGroup[] = "Church";
    int kind{};
    float x{}, y{};
    bool wall{};
};
}
