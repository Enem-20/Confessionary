#pragma once

namespace Gameplay::Components {
struct FollowPath {
    static const FollowPath defaults;
    float speed{defaults.speed};
    bool rotate{};
    float turnSpeed{defaults.turnSpeed};
};
}
