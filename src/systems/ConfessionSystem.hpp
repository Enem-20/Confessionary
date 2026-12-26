#pragma once

#include "scene/SceneTypes.hpp"
#include "confession/ConfessionView.hpp"

namespace Gameplay {
struct MovementState;
struct ServiceState;
struct SpriteState;
struct ViewState;
struct VisionState;

struct ConfessionSystem {
    static constexpr auto phase = FramePhase::Rendering;

    static constexpr int order = 40;
    ConfessionView hud;
    bool ready{};
    Status start(Runtime&, Scenes&, const ServiceState& state);
    Status update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, const ViewState& world,
                  MovementState& movement, ServiceState& state, VisionState& vision);
    Status draw(Runtime& runtime, Scenes& scenes, const ViewState& world, ServiceState& state, SpriteState& render);
};
}
