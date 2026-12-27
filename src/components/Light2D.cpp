#include "Light2D.hpp"

namespace Gameplay::Components {
constinit const Light2D Light2D::defaults{
    .kind = 3,
    .r = 1,
    .g = 1,
    .b = 1,
    .intensity = 1,
    .radius = 1
};
}
