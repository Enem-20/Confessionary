#pragma once

#include "PathState.hpp"

namespace Gameplay {
struct PathSystem {
    static constexpr auto phase = FramePhase::Simulation;
    using Resource = PathState;

    Status start(Runtime& runtime, Scenes& scenes, PathState& paths) {
        return scenes.each<Components::FollowPath>(runtime, [&](unsigned i, Object&, auto&) -> Status {
            auto& track = paths.tracks.emplace_back();
            track.index = i;
            track.path.start(Clips::path);
            return {};
        });
    }
};
}
