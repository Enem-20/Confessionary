#include "Flicker.hpp"

namespace Gameplay::Components {
constinit const Flicker Flicker::defaults{
    .radiusDelta = .5f,
    .intensityDelta = .3f,
    .rate = 1,
    .secondary = .35f
};
}
