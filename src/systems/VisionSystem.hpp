#pragma once

#include "rendering/VisionState.hpp"
#include "rendering/LightInputs.hpp"

namespace Gameplay {
struct VisionSystem {
    static constexpr auto phase = Phases::Vision;
    using Resource = VisionState;
    LightInputs inputs;
    Status sync(Runtime&, Scenes&, const ViewState&, MovementState&, VisionState&);
    Status start(Runtime& runtime, Scenes& scenes, const ViewState& world, MovementState& movement,
                 const ServiceState& service, VisionState& vision);
    Status update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, const ViewState& world,
                  MovementState& movement, const ServiceState& state, VisionState& vision);
};
}
