#include "WindowLight.hpp"

namespace Gameplay::Components {
constinit const WindowLight WindowLight::defaults{
    .spacing = 5,
    .width = 1.25f,
    .slope = 1.2f,
    .drop = 8,
    .intensity = .75f,
    .height = 2.8f,
    .openingMask = 1,
    .panes = 3,
    .red = 186,
    .green = 223,
    .blue = 255,
    .sideIntensity = .82f,
    .beamWidth = .37f,
    .enabled = true
};
}
