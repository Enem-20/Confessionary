#include "VisionSystem.hpp"

namespace Gameplay {
Status VisionSystem::start(Runtime& runtime, Scenes& scenes, const ViewState& world, MovementState& movement,
    const ServiceState& service, VisionState& vision) {
    vision.lights.setBooth(service.booth);
    auto* focus = movement.focus(world.player);
    Components::LightingStyle style;
    bool hasStyle = false;
#if !ALPHA_PS1
    const Alpha::Engine::Material* styleMaterial{};
#endif
    auto status = scenes.each(runtime, [&](unsigned i, Object& obj) -> Status {
        if (auto* candidate = obj.getComponent<Components::LightingStyle>();
            candidate && (!hasStyle || candidate->priority > style.priority)) {
            style = *candidate;
            hasStyle = true;
#if !ALPHA_PS1
            styleMaterial = obj.getComponent<Alpha::Engine::Material>();
#endif
        }
        if (auto* eye = obj.getComponent<Components::Vision>();
            eye && (!vision.tracking || (focus && i == focus->index))) {
            vision.tracking = true;
            vision.lights.vision = *eye;
        }
        if (!vision.lights.bind(obj, world.position(obj))) return fail("Too many lights or obstacles");
        return {};
    });
    if (status) {
        vision.lights.setStyle(style);
#if !ALPHA_PS1
        vision.lights.setShader(runtime.resources(), styleMaterial);
#endif
    }
    return status;
}

Status VisionSystem::update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, const ViewState& world,
    MovementState& movement, const ServiceState& state, VisionState& vision) {
    if (vision.tracking || state.present()) vision.aim(bounds(runtime, scenes), keys, world, movement, state);
    return {};
}
}
