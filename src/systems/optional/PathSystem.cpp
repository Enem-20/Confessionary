#include "PathSystem.hpp"

namespace Gameplay {
Status PathSystem::start(Runtime& runtime, Scenes& scenes, PathState& paths) {
    return scenes.each<Components::FollowPath>(runtime, [&](unsigned i, Object&, auto&) -> Status {
        auto& track = paths.tracks.emplace_back();
        track.index = i;
        track.path.start(Clips::path);
        return {};
    });
}
}
