#pragma once

#include "scene/Coordinates.hpp"
#include "scene/SceneTypes.hpp"

namespace Gameplay {
struct MovementState {
    struct Actor {
        unsigned index{};
        int player{-1};
        Physics controller;
        Point offset{}, displacement{}, direction{}, box{}, pixel{};
        float depth{};
        bool paused{}, active{true};
        Components::Movement config;
        Point position() const { return controller.position(); }
        Point anchor(Object& obj) const {
            const auto& p = obj.transform().position;
            return Point{p.x / Coordinates::pixelsPerUnit - controller.origin.x, controller.origin.y - p.y / Coordinates::pixelsPerUnit} + offset;
        }
        bool walking() const { return controller.velocity.length() > .02f; }
        void bind(Object& obj) {
            auto* binding = obj.getComponent<Components::PlayerInput>();
            player = binding ? binding->player : -1;
            auto* sprite = obj.getComponent<Components::SpriteOffset>();
            depth = sprite ? sprite->z : 0;
        }
    };
    Scenes::Storage::Indexed<Actor, "Movement"> actors;
    unsigned obstacleRevision{};

    Actor* find(unsigned index) { return actors.find(index); }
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
};
}
