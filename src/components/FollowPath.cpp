#include "FollowPath.hpp"

namespace Gameplay::Components {
constinit const FollowPath FollowPath::defaults{
    .speed = 1,
    .turnSpeed = 180
};
}
