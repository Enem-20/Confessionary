#pragma once

namespace Gameplay::Components {
struct Movement {
    static const Movement defaults;
    float speed{defaults.speed}, acceleration{defaults.acceleration}, deceleration{defaults.deceleration};
};
}
