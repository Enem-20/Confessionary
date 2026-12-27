#pragma once

#include "movement/MotionFrame.hpp"
#include "movement/MovementState.hpp"
#include "scene/ViewState.hpp"

namespace Gameplay {
struct PathState;
struct PhysicsSystem {
    static constexpr auto phase = FramePhase::Physics;
    Status update(Runtime&, Scenes&, float, const Commands&, const ViewState&,
#if ALPHA_GAME_OPTIONAL_SCENES
                  PathState&,
#endif
                  MovementState&, const MotionFrame&);
};
}
