#pragma once

#include "components/FollowPath.hpp"
#include "movement/PathState.hpp"

namespace Gameplay {
struct PathSystem {
    static constexpr auto phase = FramePhase::Simulation;
    using Resource = PathState;
    Scenes::Selection<Alpha::Engine::ComponentMatch::All, Components::FollowPath> followers;
    Status refresh(Runtime& runtime, Scenes& scenes, PathState& paths);
    Status start(Runtime& runtime, Scenes& scenes, PathState& paths);
    Status update(Runtime&, Scenes&, float, const Commands&, PathState&);
};
}
