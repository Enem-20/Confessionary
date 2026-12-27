#pragma once

namespace Gameplay::Components {
struct SightFogOccluder {
    static const SightFogOccluder defaults;
    float x{}, y{}, width{defaults.width}, height{defaults.height};
    bool enabled{defaults.enabled};
    float opacity{defaults.opacity};
    float falloffDistance{defaults.falloffDistance};
    bool useObstacle{};
};
}
