#include "PhysicsSystem.hpp"
#include "movement/MovementState.hpp"
#include "scene/ViewState.hpp"
#if ALPHA_GAME_OPTIONAL_SCENES
#include "movement/PathState.hpp"
#endif

namespace Gameplay {
Status PhysicsSystem::update(Runtime& runtime, Scenes& scenes, float dt, const Commands&, const ViewState& view,
#if ALPHA_GAME_OPTIONAL_SCENES
                             PathState& paths,
#endif
                             MovementState& state, const MotionFrame& frame) {
    if (frame.plan == MotionPlan::Level && frame.level.destination != scenes.count()) return {};
    if (frame.plan == MotionPlan::Sync) {
        scenes.sync(runtime);
        return {};
    }
    auto result = scenes.simulate(
        runtime, dt,
        [&](float step) {
            for (auto& actor : state.actors) {
                if (!actor.active) continue;
                if (!actor.paused)
                    actor.controller.steer(actor.direction, actor.config, step);
                else
                    actor.controller.stop();
            }
#if ALPHA_GAME_OPTIONAL_SCENES
            paths.step(runtime, scenes, step);
#endif
        },
        frame.plan == MotionPlan::Level ? 1.f / 60 : .02f);
    if (!result) return result;
#if ALPHA_GAME_OPTIONAL_SCENES
    paths.sync(runtime, scenes, view);
#endif
    for (auto& actor : state.actors) {
        if (!actor.active || actor.paused) continue;
        auto p = actor.position();
        actor.displacement = p - actor.displacement;
        auto& transform = scenes.object(runtime, actor.index)->transform().position;
        auto pixel = Coordinates{view.originY}.pixels(p - actor.offset);
        actor.pixel = pixel;
        transform.x = pixel.x;
        transform.y = pixel.y;
    }
    scenes.sync(runtime);
    return {};
}
}
