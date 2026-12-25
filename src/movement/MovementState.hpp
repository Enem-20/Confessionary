#pragma once

#include "scene/SceneTypes.hpp"

namespace Gameplay {
struct MovementState {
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
    Scenes::Storage::Indexed<Actor, "Movement"> actors;
    bool pathsPresent{}, otherBodies{};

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
