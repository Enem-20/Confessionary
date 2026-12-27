#include "MotionInputSystem.hpp"
#include "components/Velocity.hpp"
#include "input/Commands.hpp"
#include "movement/MovementState.hpp"
#include "scene/ViewState.hpp"
#if ALPHA_GAME_OPTIONAL_SCENES
#include "movement/PathState.hpp"
#endif

namespace Gameplay {
Status MotionInputSystem::update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys,
                                 const ViewState& view,
#if ALPHA_GAME_OPTIONAL_SCENES
                                 const PathState& paths,
#endif
                                 MovementState& state, MotionFrame& frame) {
#if ALPHA_GAME_OPTIONAL_SCENES
    const bool pathsPresent = paths.moving;
#else
    constexpr bool pathsPresent = false;
#endif
    bool bodies = runtime.mayHaveComponent<Components::RigidBody2D>();
#if ALPHA_PHYSICS_3D
    bodies |= runtime.mayHaveComponent<Components::RigidBody3D>();
#endif
    bool moving = false;
    for (auto& actor : state.actors) {
        if (actor.paused) {
            actor.displacement = {};
            continue;
        }
        moving = true;
        actor.displacement = actor.position();
        actor.direction = keys.forPlayer(actor.player).motion.direction;
        if (actor.player < 0 && actor.config.speed > 0)
            if (auto* velocity = scenes.object(runtime, actor.index)->getComponent<Components::Velocity>())
                actor.direction = Point{velocity->x, -velocity->y} * (1.f / (Coordinates::pixelsPerUnit * actor.config.speed));
    }
    frame.plan = motionPlan(view.camera >= 0, state.actors.size() != 0, moving, pathsPresent, bodies);
    if (frame.plan == MotionPlan::Level) {
        if (auto status = devices.read(runtime, scenes, frame.level); !status) return status;
        if (frame.level.destination == scenes.count()) LevelMovementSystem::drive(runtime, scenes, dt, frame.level);
    }
    return {};
}
}
