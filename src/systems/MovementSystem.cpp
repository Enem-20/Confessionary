#include "MovementSystem.hpp"
#include "movement/BoundaryShapes.hpp"
#include "components/Movement.hpp"
#include "components/Obstacle.hpp"
#include "components/PlayerBody.hpp"
#include "movement/Controller.hpp"
#include "components/PlayerInput.hpp"
#include "components/SpriteOffset.hpp"
#include "scene/ViewState.hpp"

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
}

void MovementState::Actor::bind(Object& obj) {
    auto* binding = obj.getComponent<Components::PlayerInput>();
    player = binding ? binding->player : -1;
    auto* sprite = obj.getComponent<Components::SpriteOffset>();
    depth = sprite ? sprite->z : 0;
}

Status MovementSystem::validateActor(const Object& obj) {
    const auto* body = obj.getComponent<Components::PlayerBody>();
    if (!obj.getComponent<Components::Movement>())
        return body ? fail("PlayerBody requires Movement") : Status{};
    return validateBody(obj, body);
}

Status MovementSystem::prepare(const Scenes::Pending& pending, Scenes::BodyBudget& budget) {
    unsigned actors = 0;
    for (unsigned i = 0; i < pending.size(); ++i) {
        const auto* obj = pending.object(i);
        if (!obj) return fail("Missing movement object");
        if (!obj->active()) continue;
        if (auto result = validateActor(*obj); !result) return result;
        if (obj->getComponent<Components::Movement>()) {
            ++actors;
            ++budget.flat;
        }
        if (auto* marker = obj->getComponent<Components::Boundary>()) {
            const auto shape = boundaryShape(*marker);
            if (shape.empty()) return fail("Unknown boundary contour");
            budget.flat += shape.size();
        }
        if (obj->getComponent<Components::Obstacle>() && !obj->getComponent<Components::RigidBody2D>())
            ++budget.flat;
    }
    if (!Scenes::Storage::accepts<"Movement">(actors)) return fail("Movement storage exhausted");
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
        if (auto* marker = obj.getComponent<Components::Boundary>()) {
            const auto shape = boundaryShape(*marker);
            if (shape.empty() || !geometry.boundary(scenes.physics.plane(), view.position(obj), shape))
                return fail("Cannot create boundary");
        }
        return {};
    });
}

Status MovementSystem::update(Runtime& runtime, Scenes& scenes, float, const Commands&, const ViewState& view,
                              MovementState& state) {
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
        actor.config = {movement.speed, movement.acceleration, movement.deceleration};
        return {};
    };
    return movers.each(scenes, runtime, control);
}
}
