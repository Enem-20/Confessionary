#pragma once

namespace Gameplay::Components {
struct LightCone {
    static const LightCone defaults;
    float angleOffset{}, width{defaults.width}, radius{defaults.radius};
};
}
