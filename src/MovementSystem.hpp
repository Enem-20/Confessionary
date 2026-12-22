#pragma once

#include "ViewSystem.hpp"
#include "SceneList.hpp"
#if !ALPHA_PS1
#include <deque>
#endif
#if ALPHA_GAME_OPTIONAL_SCENES
#include "PathSystem.hpp"
#endif

namespace Gameplay {
inline constexpr Point boundary[]{
#include "../assets/Boundary.inc"
};

struct MovementSystem {
#if ALPHA_GAME_OPTIONAL_SCENES
    using Dependencies = Uses<ViewSystem, PathSystem>;
#else
    using Dependencies = Uses<ViewSystem>;
#endif
    struct Actor {
        unsigned index{};
        int player{-1};
        Physics controller;
        Point offset{}, displacement{}, direction{};
        float depth{};
        bool paused{}, active{true}, present{};
        Components::Movement config;
        Point position() const { return controller.position(); }
        Point anchor(Object& obj) const {
            const auto& p = obj.transform().position;
            return Point{p.x / 10 - controller.origin.x, controller.origin.y - p.y / 10} + offset;
        }
        bool walking() const { return controller.velocity.length() > .02f; }
        void bind(Object& obj) {
            auto* binding = obj.getComponent<Components::PlayerInput>();
            player = binding ? binding->player : -1;
        }
    };
#if ALPHA_PS1
    SceneList<Actor, "Movement"> actors;
#else
    std::deque<Actor> actors;
    std::vector<Actor*> byIndex;
#endif
    bool pathsPresent{}, otherBodies{};

    Actor* find(unsigned index) {
#if ALPHA_PS1
        for (auto& actor : actors)
            if (actor.index == index) return &actor;
        return nullptr;
#else
        return index < byIndex.size() ? byIndex[index] : nullptr;
#endif
    }
    Status attach(Scenes& scenes, unsigned i, Object& obj, Point origin) {
        if (obj.getComponent<Components::RigidBody2D>())
            return fail("Movement and RigidBody2D cannot own the same body");
        if (actors.size() == actors.max_size()) return fail("Movement storage exhausted");
        Actor actor;
        actor.index = i;
        actor.bind(obj);
        actor.controller.origin = origin;
        Point size{};
        if (auto* body = obj.getComponent<Components::PlayerBody>()) {
            if (body->radius < 0 || (!body->radius && (body->width <= 0 || body->height <= 0)))
                return fail("Invalid PlayerBody dimensions");
            actor.offset = {body->offsetX, body->offsetY};
            if (body->radius > 0)
                actor.controller.bodyRadius = body->radius;
            else
                size = {body->width, body->height};
        }
        if (!actor.controller.spawn(scenes.physics.plane(), actor.anchor(obj), size))
            return fail("Cannot create movement body");
        if (auto* offset = obj.getComponent<Components::SpriteOffset>()) actor.depth = offset->z;
        actors.push_back(actor);
#if !ALPHA_PS1
        if (i >= byIndex.size()) byIndex.resize(i + 1);
        byIndex[i] = &actors.back();
#endif
        return {};
    }
    Actor* focus(int player) {
        Actor* first{};
        for (auto& actor : actors) {
            if (!actor.active) continue;
            if (actor.player == player) return &actor;
            if (!first || (actor.player >= 0 && (first->player < 0 || actor.player < first->player)))
                first = &actor;
        }
        return first;
    }
    Status start(Runtime& runtime, Scenes& scenes, ViewSystem& view, auto&...) {
        Physics geometry;
        geometry.origin = {16, view.originY / 10};
        return scenes.each(runtime, [&](unsigned i, Object& obj) -> Status {
            auto* rigid = obj.getComponent<Components::RigidBody2D>();
            if (rigid) otherBodies = true;
#if ALPHA_PHYSICS_3D
            if (obj.getComponent<Components::RigidBody3D>()) otherBodies = true;
#endif
            if (obj.getComponent<Components::Movement>()) {
                if (auto status = attach(scenes, i, obj, geometry.origin); !status) return status;
            } else if (obj.getComponent<Components::PlayerBody>())
                return fail("PlayerBody requires Movement");
            if (obj.getComponent<Components::Boundary>() &&
                !geometry.boundary(scenes.physics.plane(), view.position(obj), boundary))
                return fail("Cannot create boundary");
            if (auto* obstacle = obj.getComponent<Components::Obstacle>())
                if (!rigid && !geometry.obstacle(scenes.physics.plane(), view.position(obj), *obstacle))
                    return fail("Cannot create obstacle");
            if (obj.getComponent<Components::FollowPath>()) pathsPresent = true;
            return {};
        });
    }
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, ViewSystem& view,
                  auto&... paths) {
        bool simulate = pathsPresent || otherBodies;
        bool controlled = false;
        for (auto& actor : actors) actor.present = false;
        auto control = [&](unsigned i, Object& obj, const Components::Movement& movement) -> Status {
            auto* known = find(i);
            if (!known) {
                if (auto result = attach(scenes, i, obj, {16, view.originY / 10}); !result) return result;
                known = &actors.back();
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
        for (auto& actor : actors)
            if (!actor.present && actor.active) {
                actor.active = actor.paused = false;
                actor.controller.setEnabled(false);
            }
        if (view.camera < 0 && !controlled && !pathsPresent) return scenes.updateControls(runtime, dt);
        if (!simulate) {
            scenes.sync(runtime);
            return {};
        }
        scenes.simulate(
            runtime, dt,
            [&](float step) {
                for (auto& actor : actors) {
                    if (!actor.active) continue;
                    if (!actor.paused)
                        actor.controller.steer(actor.direction, actor.config, step);
                    else
                        actor.controller.stop();
                }
                (paths.step(runtime, scenes, step), ...);
            },
            .02f);
        (paths.sync(runtime, scenes, view), ...);
        for (auto& actor : actors) {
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
