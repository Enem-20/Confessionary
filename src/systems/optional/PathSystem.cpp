#include "PathSystem.hpp"
#include "components/FollowPath.hpp"
#include "input/Commands.hpp"

namespace Gameplay {
Status PathSystem::start(Runtime& runtime, Scenes& scenes, PathState& paths) {
    return refresh(runtime, scenes, paths);
}

Status PathSystem::update(Runtime& runtime, Scenes& scenes, float, const Commands&, PathState& paths) {
    return refresh(runtime, scenes, paths);
}

Status PathSystem::refresh(Runtime& runtime, Scenes& scenes, PathState& paths) {
    paths.moving = false;
    paths.tracks.eraseIf([&](PathState::Track& track) {
        track.active = false;
        auto* obj = scenes.object(runtime, track.index);
        return !obj || !obj->getComponent<Components::FollowPath>();
    });
    return followers.each(scenes, runtime, [&](unsigned i, Object&) -> Status {
        if (auto* track = paths.tracks.find(i)) track->active = true;
        else {
            PathState::Track item{};
            item.index = i;
            item.active = true;
            item.path.start(Clips::path);
            if (!paths.tracks.append(item)) return fail("Path storage exhausted");
        }
        paths.moving = true;
        return {};
    });
}
}
