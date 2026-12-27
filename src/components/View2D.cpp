#include "View2D.hpp"

namespace Gameplay::Components {
constinit const View2D View2D::defaults{
    .halfHeight = 5,
    .cameraZ = -10,
    .originY = 120
};
}
