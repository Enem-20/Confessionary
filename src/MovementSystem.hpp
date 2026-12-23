#pragma once

#include "ViewState.hpp"
#include "MovementState.hpp"
#include <LevelControls.hpp>
#if ALPHA_GAME_OPTIONAL_SCENES
#include "systems/optional/PathState.hpp"
#endif

namespace Gameplay {
inline constexpr Point boundary[]{
#include "../assets/Boundary.inc"
};

struct MovementSystem {
    static constexpr auto phase = FramePhase::Physics;
    using Resource = MovementState;
    [[no_unique_address]] LevelControls levelControls;

    static Status validateActor(const Object& obj) {
        const auto* body = obj.getComponent<Components::PlayerBody>();
        if (!obj.getComponent<Components::Movement>())
            return body ? fail("PlayerBody requires Movement") : Status{};
        if (obj.getComponent<Components::RigidBody2D>())
            return fail("Movement and RigidBody2D cannot own the same body");
        if (body && (!(body->radius >= 0) || (!body->radius && !(body->width > 0 && body->height > 0))))
            return fail("Invalid PlayerBody dimensions");
        return {};
    }

    static Status prepare(const Scenes::Pending& pending, Scenes::BodyBudget& budget) {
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

    Status attach(MovementState& state, Scenes& scenes, unsigned i, Object& obj, Point origin) {
        if (auto result = validateActor(obj); !result) return result;
        if (state.actors.full()) return fail("Movement storage exhausted");
        MovementState::Actor actor;
        actor.index = i;
        actor.bind(obj);
        actor.controller.origin = origin;
        Point size{};
        if (auto* body = obj.getComponent<Components::PlayerBody>()) {
            actor.offset = {body->offsetX, body->offsetY};
            if (body->radius > 0)
                actor.controller.bodyRadius = body->radius;
            else
                size = {body->width, body->height};
        }
        if (!actor.controller.spawn(scenes.physics.plane(), actor.anchor(obj), size))
            return fail("Cannot create movement body");
        if (auto* offset = obj.getComponent<Components::SpriteOffset>()) actor.depth = offset->z;
        if (!state.actors.append(actor)) return fail("Movement storage exhausted");
        return {};
    }
    Status start(Runtime& runtime, Scenes& scenes, const ViewState& view, MovementState& state) {
        Physics geometry;
        geometry.origin = {16, view.originY / 10};
        return scenes.each(runtime, [&](unsigned i, Object& obj) -> Status {
            auto* rigid = obj.getComponent<Components::RigidBody2D>();
            if (rigid) state.otherBodies = true;
#if ALPHA_PHYSICS_3D
            if (obj.getComponent<Components::RigidBody3D>()) state.otherBodies = true;
#endif
            if (obj.getComponent<Components::Movement>()) {
                if (auto status = attach(state, scenes, i, obj, geometry.origin); !status) return status;
            } else if (obj.getComponent<Components::PlayerBody>())
                return fail("PlayerBody requires Movement");
            if (obj.getComponent<Components::Boundary>() &&
                !geometry.boundary(scenes.physics.plane(), view.position(obj), boundary))
                return fail("Cannot create boundary");
            if (auto* obstacle = obj.getComponent<Components::Obstacle>())
                if (!rigid && !geometry.obstacle(scenes.physics.plane(), view.position(obj), *obstacle))
                    return fail("Cannot create obstacle");
            if (obj.getComponent<Components::FollowPath>()) state.pathsPresent = true;
            return {};
        });
    }
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, const ViewState& view,
#if ALPHA_GAME_OPTIONAL_SCENES
                  PathState& paths,
#endif
                  MovementState& state) {
        bool simulate = state.pathsPresent || state.otherBodies;
        bool controlled = false;
        for (auto& actor : state.actors) actor.present = false;
        auto control = [&](unsigned i, Object& obj, const Components::Movement& movement) -> Status {
            auto* known = state.find(i);
            if (!known) {
                if (auto result = attach(state, scenes, i, obj, {16, view.originY / 10}); !result) return result;
                known = &state.actors.back();
            }
            auto& actor = *known;
            if (!actor.active) {
                actor.controller.teleport(actor.anchor(obj));
                actor.controller.setEnabled(true);
                actor.active = true;
            }
            actor.present = controlled = true;
            actor.bind(obj);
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
                    actor.direction = Point{velocity->x, -velocity->y} * (.1f / movement.speed);
            return {};
        };
        if (auto status = scenes.each<Components::Movement>(runtime, control); !status) return status;
        for (auto& actor : state.actors)
            if (!actor.present && actor.active) {
                actor.active = actor.paused = false;
                actor.controller.setEnabled(false);
            }
        if (view.camera < 0 && !controlled && !state.pathsPresent) return levelControls.update(runtime, scenes, dt);
        if (!simulate) {
            scenes.sync(runtime);
            return {};
        }
        scenes.simulate(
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
#if ALPHA_GAME_OPTIONAL_SCENES
        paths.sync(runtime, scenes, view);
#endif
        for (auto& actor : state.actors) {
            if (!actor.active || actor.paused) continue;
            auto p = actor.position();
            actor.displacement = p - actor.displacement;
            auto& transform = scenes.object(runtime, actor.index)->transform().position;
            transform.x = 160 + (p.x - actor.offset.x) * 10;
            transform.y = view.originY - (p.y - actor.offset.y) * 10;
        }
        scenes.sync(runtime);
        return {};
    }
};
}
