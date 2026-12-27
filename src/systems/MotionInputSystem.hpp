#pragma once

#include "movement/MotionFrame.hpp"
#include "scene/SceneTypes.hpp"

namespace Gameplay {
struct MovementState;
struct ViewState;
struct PathState;
struct MotionInputSystem {
    static constexpr auto phase = Phases::MotionInput;
    using Resource = MotionFrame;
    [[no_unique_address]] LevelDevices devices;
    Status update(Runtime&, Scenes&, float, const Commands&, const ViewState&,
#if ALPHA_GAME_OPTIONAL_SCENES
                  const PathState&,
#endif
                  MovementState&, MotionFrame&);
};
}
