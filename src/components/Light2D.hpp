#pragma once

namespace Gameplay::Components {
struct Light2D {
    static const Light2D defaults;
    int kind{defaults.kind};
    float r{defaults.r}, g{defaults.g}, b{defaults.b}, intensity{defaults.intensity}, inner{}, radius{defaults.radius};
};
}
