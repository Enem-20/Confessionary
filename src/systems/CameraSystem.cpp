#include "CameraSystem.hpp"
#include "components/CameraFollower.hpp"
#include "camera/CameraFollow.hpp"
#include "scene/ViewState.hpp"
#include "service/ServiceState.hpp"

namespace Gameplay {
Status CameraSystem::start(Runtime&, Scenes&, ViewState& world, MovementState& movement) {
    auto* actor = movement.focus(world.player);
    if (actor && world.fov > 0)
        world.view.halfHeight = world.view.halfHeightAt(actor->depth, world.cameraZ, world.fov);
    return {};
}

Status CameraSystem::update(Runtime& runtime, Scenes& scenes, float dt, const Commands&, ViewState& world,
    MovementState& movement, const ServiceState& state) {
    auto* actor = movement.focus(world.player);
    if (world.camera < 0 || !actor) return {};
    if (world.fov > 0) {
        const auto aspect = world.view.halfWidth / world.view.halfHeight;
        world.view.halfHeight = world.view.halfHeightAt(actor->depth, world.cameraZ, world.fov);
        world.view.halfWidth = world.view.halfHeight * aspect;
    }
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
}
