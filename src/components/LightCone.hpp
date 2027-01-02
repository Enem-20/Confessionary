#pragma once

namespace Gameplay::Components {
struct LightCone {
    static constexpr char editorGroup[] = "Lighting";
    static const LightCone defaults;
    float angleOffset{}, width{defaults.width}, radius{defaults.radius};
};
}
