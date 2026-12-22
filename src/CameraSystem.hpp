#pragma once

#include "CameraFollow.hpp"
#include "ViewState.hpp"
#include "ServiceState.hpp"

namespace Gameplay {
struct CameraSystem {
    static constexpr auto phase = FramePhase::Camera;

    Status start(Runtime&, Scenes&, ViewState& world, MovementState& movement) {
        auto* actor = movement.focus(world.player);
        if (actor && world.fov > 0)
            world.view.halfHeight = world.view.halfHeightAt(actor->depth, world.cameraZ, world.fov);
        return {};
    }
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands&, ViewState& world,
                  MovementState& movement, const ServiceState& state) {
        auto* actor = movement.focus(world.player);
        if (world.camera < 0 || !actor) return {};
        auto* player = scenes.object(runtime, actor->index);
        auto* camera = scenes.object(runtime, world.camera);
        if (!camera || !player) return {};
        auto* follower = player->getComponent<Components::CameraFollower>();
        if (!follower) follower = camera->getComponent<Components::CameraFollower>();
        if (follower) {
            followCamera(world.view, state.service().inside ? state.booth : actor->position(),
                         *follower, dt);
            world.place(*camera, world.view.centre);
        }
        return {};
    }
};
}
