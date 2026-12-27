#pragma once

#include "movement/MotionFrame.hpp"
#include "scene/SceneTypes.hpp"

namespace Gameplay {
struct MovementState;
struct ViewState;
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
