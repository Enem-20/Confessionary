#include "CameraFollower.hpp"

namespace Gameplay::Components {
constinit const CameraFollower CameraFollower::defaults{
    .mode = static_cast<int>(CameraFollower::Mode::DeadZone),
    .deadZone = .5f,
    .smoothSpeed = 5,
    .deadZoneSpeed = 1
};
}
