#include "VisionSystem.hpp"
#include "components/LightingStyle.hpp"
#include "components/Vision.hpp"
#include "scene/Viewport.hpp"
#include "input/Commands.hpp"

namespace Gameplay {
Status VisionSystem::start(Runtime& runtime, Scenes& scenes, const ViewState& world, MovementState& movement,
    const ServiceState& service, VisionState& vision) {
    vision.lights.setBooth(service.booth);
    return sync(runtime, scenes, world, movement, vision);
}

Status VisionSystem::sync(Runtime& runtime, Scenes& scenes, const ViewState& world, MovementState& movement,
                          VisionState& vision) {
    auto revision = runtime.membershipRevision();
    if (!revision) return fail(revision.error());
    auto* focus = movement.focus(world.player);
    auto index = focus ? focus->index : ~0u;
    if (!inputs.changed(*revision, index, world.originY, movement.obstacleRevision)) return {};
    inputs.clear();
    ChurchLighting::Budget budget;
    for (unsigned i = 0; i < scenes.objectCount(); ++i) {
        auto* object = scenes.object(runtime, i);
        if (!object) continue;
        if (!inputs.capture(*object)) return fail("Lighting storage exhausted");
        if (object->active() && !vision.lights.accepts(*object, world.position(*object), budget))
            return fail("Too many lights or obstacles");
    }
    vision.tracking = false;
    vision.lights.clear();
    Components::LightingStyle style;
    bool hasStyle = false;
    for (unsigned i = 0; i < scenes.objectCount(); ++i) {
        auto* object = scenes.object(runtime, i);
        if (!object) continue;
        Object& obj = *object;
        if (!obj.active()) continue;
        if (auto* candidate = obj.getComponent<Components::LightingStyle>();
            candidate && (!hasStyle || candidate->priority > style.priority)) {
            style = *candidate;
            hasStyle = true;
        }
        if (auto* eye = obj.getComponent<Components::Vision>();
            eye && (!vision.tracking || (focus && i == focus->index))) {
            vision.tracking = true;
            vision.lights.vision = *eye;
        }
        if (!vision.lights.bind(obj, world.position(obj))) return fail("Too many lights or obstacles");
    }
    vision.lights.setStyle(style);
    if (!vision.lights.configure()) return fail("Cannot configure scene lighting");
    inputs.commit(*revision, index, world.originY, movement.obstacleRevision);
    return {};
}

Status VisionSystem::update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, const ViewState& world,
    MovementState& movement, const ServiceState& state, VisionState& vision) {
    if (auto result = sync(runtime, scenes, world, movement, vision); !result) return result;
    if (vision.tracking || state.present()) vision.aim(bounds(runtime, scenes), keys, world, movement, state);
    return {};
}
}
