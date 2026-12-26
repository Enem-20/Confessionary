#include "MovementSystem.hpp"
#include "scene/ViewState.hpp"
#if ALPHA_GAME_OPTIONAL_SCENES
#include "movement/PathState.hpp"
#endif

namespace Gameplay {
namespace {
struct ActorShape {
    Point offset{}, box{};
    float radius{Physics{}.bodyRadius};

    explicit ActorShape(const Components::PlayerBody* body) {
        if (body) {
            offset = {body->offsetX, body->offsetY};
            if (body->radius > 0) radius = body->radius;
            else box = {body->width, body->height};
        }
    }

    bool sync(MovementState::Actor& actor, Physics::World& world) const {
        if (Coordinates::same(actor.offset, offset) && Coordinates::same(actor.box, box) &&
            actor.controller.bodyRadius == radius) return true;
        auto anchor = actor.position() + (offset - actor.offset);
        if (!actor.controller.reshape(world, anchor, box, radius)) return false;
        actor.offset = offset;
        actor.box = box;
        return true;
    }
};

Status validateBody(const Object& obj, const Components::PlayerBody* body) {
    if (obj.getComponent<Components::RigidBody2D>())
        return fail("Movement and RigidBody2D cannot own the same body");
    if (body && (!(body->radius >= 0) || (!body->radius && !(body->width > 0 && body->height > 0))))
        return fail("Invalid PlayerBody dimensions");
    return {};
}

constexpr Point boundary[]{
#include "data/Boundary.inc"
};
}

Status MovementSystem::validateActor(const Object& obj) {
    const auto* body = obj.getComponent<Components::PlayerBody>();
    if (!obj.getComponent<Components::Movement>())
        return body ? fail("PlayerBody requires Movement") : Status{};
    return validateBody(obj, body);
}

Status MovementSystem::prepare(const Scenes::Pending& pending, Scenes::BodyBudget& budget) {
    [[maybe_unused]] unsigned actors = 0;
    for (unsigned i = 0; i < pending.size(); ++i) {
        const auto* obj = pending.object(i);
        if (!obj) return fail("Missing movement object");
        if (!obj->active()) continue;
        if (auto result = validateActor(*obj); !result) return result;
        if (obj->getComponent<Components::Movement>()) {
            ++actors;
            ++budget.flat;
        }
        if (obj->getComponent<Components::Boundary>())
            budget.flat += std::size(boundary);
        if (obj->getComponent<Components::Obstacle>() && !obj->getComponent<Components::RigidBody2D>())
            ++budget.flat;
    }
#if ALPHA_PS1
    if (actors > Scenes::Storage::capacity("Movement")) return fail("Movement storage exhausted");
#endif
    return {};
}

Status MovementSystem::attach(MovementState& state, Scenes& scenes, unsigned i, Object& obj, Point origin) {
    if (auto result = validateActor(obj); !result) return result;
    if (state.actors.full()) return fail("Movement storage exhausted");
    MovementState::Actor actor;
    actor.index = i;
    const auto& position = obj.transform().position;
    actor.pixel = {position.x, position.y};
    actor.bind(obj);
    actor.controller.origin = origin;
    ActorShape shape(obj.getComponent<Components::PlayerBody>());
    actor.offset = shape.offset;
    actor.box = shape.box;
    actor.controller.bodyRadius = shape.radius;
    if (!actor.controller.spawn(scenes.physics.plane(), actor.anchor(obj), actor.box))
        return fail("Cannot create movement body");
    if (!state.actors.append(actor)) {
        actor.controller.release();
        return fail("Movement storage exhausted");
    }
    return {};
}

Status MovementSystem::start(Runtime& runtime, Scenes& scenes, const ViewState& view, MovementState& state) {
    Physics geometry;
    geometry.origin = Coordinates{view.originY}.origin();
    if (auto result = obstacles.sync(runtime, scenes, state.obstacleRevision); !result) return result;
    return scenes.each(runtime, [&](unsigned i, Object& obj) -> Status {
        if (obj.getComponent<Components::Movement>()) {
            if (auto status = attach(state, scenes, i, obj, geometry.origin); !status) return status;
        } else if (obj.getComponent<Components::PlayerBody>())
            return fail("PlayerBody requires Movement");
        if (obj.getComponent<Components::Boundary>() &&
            !geometry.boundary(scenes.physics.plane(), view.position(obj), boundary))
            return fail("Cannot create boundary");
        return {};
    });
}

Status MovementSystem::update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, const ViewState& view,
#if ALPHA_GAME_OPTIONAL_SCENES
    PathState& paths,
#endif
    MovementState& state) {
#if ALPHA_GAME_OPTIONAL_SCENES
    const bool pathsPresent = paths.moving;
#else
    constexpr bool pathsPresent = false;
#endif
    bool simulate = pathsPresent || runtime.mayHaveComponent<Components::RigidBody2D>();
#if ALPHA_PHYSICS_3D
    simulate |= runtime.mayHaveComponent<Components::RigidBody3D>();
#endif
    bool controlled = false;
    state.actors.eraseIf([&](MovementState::Actor& actor) {
        auto* obj = scenes.object(runtime, actor.index);
        if (obj && obj->active() && obj->getComponent<Components::Movement>()) return false;
        actor.controller.release();
        return true;
    });
    if (auto result = obstacles.sync(runtime, scenes, state.obstacleRevision); !result) return result;
    auto control = [&](unsigned i, Object& obj) -> Status {
        auto& movement = *obj.getComponent<Components::Movement>();
        auto* known = state.find(i);
        if (!known) {
            if (auto result = attach(state, scenes, i, obj, Coordinates{view.originY}.origin()); !result) return result;
            known = &state.actors.back();
        }
        auto& actor = *known;
        const auto origin = Coordinates{view.originY}.origin();
        const bool shifted = !Coordinates::same(actor.controller.origin, origin);
        actor.controller.origin = origin;
        controlled = true;
        actor.bind(obj);
        const auto* body = obj.getComponent<Components::PlayerBody>();
        if (auto status = validateBody(obj, body); !status) return status;
        if (!ActorShape(body).sync(actor, scenes.physics.plane())) return fail("Cannot update movement body");
        const auto& position = obj.transform().position;
        const Point pixel{position.x, position.y};
        if (shifted || !Coordinates::same(actor.pixel, pixel)) {
            actor.controller.teleport(actor.anchor(obj));
            actor.pixel = pixel;
        }
        if (actor.paused) {
            actor.displacement = {};
            return {};
        }
        simulate = true;
        actor.config = movement;
        actor.displacement = actor.position();
        actor.direction = keys.forPlayer(actor.player).motion.direction;
        if (actor.player < 0 && movement.speed > 0)
            if (auto* velocity = obj.getComponent<Components::Velocity>())
                actor.direction = Point{velocity->x, -velocity->y} * (1.f / (Coordinates::pixelsPerUnit * movement.speed));
        return {};
    };
    if (auto status = movers.each(scenes, runtime, control); !status) return status;
    if (view.camera < 0 && !controlled && !pathsPresent) return levelControls.update(runtime, scenes, dt);
    if (!simulate) {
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
        .02f);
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
