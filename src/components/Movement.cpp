#include "Movement.hpp"

namespace Gameplay::Components {
constinit const Movement Movement::defaults{
    .speed = 1,
    .acceleration = 3,
    .deceleration = 3
};
}
