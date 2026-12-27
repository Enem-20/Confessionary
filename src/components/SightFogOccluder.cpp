#include "SightFogOccluder.hpp"

namespace Gameplay::Components {
constinit const SightFogOccluder SightFogOccluder::defaults{
    .width = 1,
    .height = 1,
    .enabled = true,
    .opacity = 1,
    .falloffDistance = 2.5f
};
}
