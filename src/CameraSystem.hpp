#pragma once

#include "MovementSystem.hpp"
#include "ServiceSystem.hpp"

namespace Gameplay {
struct CameraSystem {
    using Dependencies = Uses<ViewSystem, MovementSystem, ServiceSystem>;
    Status start(Runtime&, Scenes&, ViewSystem& world, MovementSystem& movement, ServiceSystem&) {
        auto* actor = movement.focus(world.player);
        if (actor && world.fov > 0)
            world.view.halfHeight = world.view.halfHeightAt(actor->depth, world.cameraZ, world.fov);
        return {};
    }
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands&, ViewSystem& world,
                  MovementSystem& movement, ServiceSystem& state) {
        auto* actor = movement.focus(world.player);
        if (world.camera < 0 || !actor) return {};
        auto* player = scenes.object(runtime, actor->index);
        auto* camera = scenes.object(runtime, world.camera);
        if (!camera || !player) return {};
        auto* follower = player->getComponent<Components::CameraFollower>();
        if (!follower) follower = camera->getComponent<Components::CameraFollower>();
        if (follower) {
            world.view.follow(state.service().inside ? state.booth : actor->position(), *follower, dt);
            world.place(*camera, world.view.centre);
        }
        return {};
    }
};
}
