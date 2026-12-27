#include "Vision.hpp"

namespace Gameplay::Components {
constinit const Vision Vision::defaults{
    .angle = 105,
    .radius = 10,
    .near = 2,
    .peripheral = .36f,
    .eye = .3f,
    .occlusionSoftness = .2f
};
}
