#include "Service.hpp"

namespace Gameplay::Components {
constinit const Service Service::defaults{
    .visitors = 5,
    .minimum = 1,
    .maximum = 4,
    .reward = 6,
    .penalty = 12,
    .streak = 3,
    .chance = .65f,
    .reach = 2.2f,
    .brightness = 2.25f
};
}
