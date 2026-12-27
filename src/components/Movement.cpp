#include "Movement.hpp"

namespace Gameplay::Components {
constinit const Movement Movement::defaults{
    .speed = 1,
    .acceleration = 2,
    .deceleration = 3
};
}
