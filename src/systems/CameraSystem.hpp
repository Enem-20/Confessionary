#pragma once

#include "scene/SceneTypes.hpp"

namespace Gameplay {
struct ViewState;
struct MovementState;
struct ServiceState;

struct CameraSystem {
    static constexpr auto phase = FramePhase::Camera;
    Status start(Runtime&, Scenes&, ViewState& world, MovementState& movement);
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands&, ViewState& world,
                  MovementState& movement, const ServiceState& state);
};
}
