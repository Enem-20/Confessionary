#pragma once

#include "ViewSystem.hpp"
#include <Alpha/Engine/Motion2D.hpp>
#include <Alpha/Engine/LightField2D.hpp>

namespace Gameplay {
namespace Clips {
#include "../../../assets/Clips.inc"
}

struct PathSystem {
    struct Track {
        unsigned index;
        Alpha::Engine::PathFollower2D path;
    };
    std::vector<Track> tracks;

    Status start(Runtime& runtime, Scenes& scenes) {
        return scenes.each<Components::FollowPath>(runtime, [&](unsigned i, Object&, auto&) -> Status {
            auto& track = tracks.emplace_back();
            track.index = i;
            track.path.start(Clips::path);
            return {};
        });
    }
    void step(Runtime& runtime, Scenes& scenes, float dt) {
        for (auto& track : tracks)
            if (auto* obj = scenes.object(runtime, track.index))
                if (auto* path = obj->getComponent<Components::FollowPath>())
                    track.path.update(Clips::path, path->speed, dt, path->rotate ? path->turnSpeed : 0);
    }
    void sync(Runtime& runtime, Scenes& scenes, const ViewSystem& view) {
        for (auto& track : tracks)
            if (auto* obj = scenes.object(runtime, track.index)) view.place(*obj, track.path.position);
    }
    const Alpha::Engine::PathFollower2D* find(const Scenes& scenes, int index) const {
        for (; index >= 0; index = scenes.parent(index))
            for (const auto& track : tracks)
                if (track.index == unsigned(index)) return &track.path;
        return nullptr;
    }
};
}
