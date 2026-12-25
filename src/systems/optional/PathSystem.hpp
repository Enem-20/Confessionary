#pragma once

#include "movement/PathState.hpp"

namespace Gameplay {
struct PathSystem {
    static constexpr auto phase = FramePhase::Simulation;
    using Resource = PathState;
    Status start(Runtime& runtime, Scenes& scenes, PathState& paths);
};
}
