#include "PointLight.hpp"

namespace Gameplay::Components {
constinit const PointLight PointLight::defaults{
    .red = 255,
    .green = 255,
    .blue = 255,
    .intensity = 1,
    .radius = 4.5f,
    .enabled = true
};
}
