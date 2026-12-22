#pragma once

#include "ViewState.hpp"

namespace Gameplay {
struct ViewSystem {
    static constexpr auto phase = FramePhase::Input;
    using Resource = ViewState;

    Status start(Runtime& runtime, Scenes& scenes, ViewState& state) {
        return scenes.each<Components::View2D>(
            runtime, [&](unsigned index, Object& obj, const auto& settings) -> Status {
                if (state.camera >= 0 && settings.priority <= state.priority) return {};
                state.camera = int(index);
                state.priority = settings.priority;
                state.player = settings.player;
                state.originY = settings.originY;
                state.view.centre = state.position(obj);
                state.view.halfHeight = std::clamp(settings.halfHeight, .1f, 1000.f);
                state.cameraZ = settings.cameraZ;
                state.fov = settings.fov;
                state.sky = settings.sky;
                auto byte = [](float n) { return unsigned(255 * std::clamp(n, 0.f, 1.f) + .5f); };
                state.background = (byte(settings.r) << 16) | (byte(settings.g) << 8) | byte(settings.b);
                return {};
            });
    }
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands&, ViewState& state) {
        state.time += dt;
        auto area = bounds(runtime, scenes);
        state.view.halfWidth = state.view.halfHeight * std::max(1, area.w) / std::max(1, area.h);
        return {};
    }
};
}
