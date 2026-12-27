#pragma once

#include "components/FollowPath.hpp"
#include "scene/ViewState.hpp"
#include <Alpha/Engine/Motion2D.hpp>
#include <Alpha/Engine/LightField2D.hpp>

namespace Gameplay {
namespace Clips {
#include "data/Clips.inc"
}

struct PathState {
    struct Track {
        unsigned index;
        Alpha::Engine::PathFollower2D path;
        bool active{};
    };
    Scenes::Storage::Indexed<Track, "FollowPath"> tracks;
    bool moving{};

    void step(Runtime& runtime, Scenes& scenes, float dt) {
        for (auto& track : tracks) {
            if (!track.active) continue;
            auto* obj = scenes.object(runtime, track.index);
            if (!obj || !obj->active()) continue;
            if (auto* path = obj->getComponent<Components::FollowPath>())
                track.path.update(Clips::path, path->speed, dt, path->rotate ? path->turnSpeed : 0);
        }
    }
    void sync(Runtime& runtime, Scenes& scenes, const ViewState& view) {
        for (auto& track : tracks) {
            if (!track.active) continue;
            auto* obj = scenes.object(runtime, track.index);
            if (obj && obj->active() && obj->getComponent<Components::FollowPath>())
                view.place(*obj, track.path.position);
        }
    }
    const Alpha::Engine::PathFollower2D* find(const Scenes& scenes, int index) const {
        for (; index >= 0; index = scenes.parent(index))
            if (auto* track = tracks.find(unsigned(index)); track && track->active) return &track->path;
        return nullptr;
    }
};
}
