#pragma once

namespace Gameplay::Components {
struct Movement {
    static constexpr char editorGroup[] = "Player & Motion";
    static const Movement defaults;
    float speed{defaults.speed}, acceleration{defaults.acceleration}, deceleration{defaults.deceleration};
};
}
