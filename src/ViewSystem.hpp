#pragma once

#include "Input.hpp"
#include <Alpha/Engine/SceneApplication.hpp>

namespace Gameplay {
using Runtime = Alpha::Engine::Runtime;
using Status = Alpha::Engine::Status;
using Object = Alpha::Engine::GameObject;
using Alpha::Engine::fail;
using Alpha::Engine::Game::Uses;

struct ViewSystem {
    static constexpr int order = -1;
    Alpha::Engine::CameraFollow2D view;
    unsigned background{};
    int camera{-1}, player{}, priority{};
    float originY{120}, cameraZ{}, fov{}, time{};
    bool sky{};

    static Point offset(Object& obj) {
        if (auto* sprite = obj.getComponent<Components::ChurchSprite>()) return {sprite->dx, sprite->dy};
        if (auto* sprite = obj.getComponent<Components::SpriteOffset>()) return {sprite->dx, sprite->dy};
        return {};
    }
    Point position(Object& obj) const {
        const auto& p = obj.transform().position;
        auto shift = offset(obj);
        return {(p.x + shift.x - 160) / 10, (originY - (p.y + shift.y)) / 10};
    }
    void place(Object& obj, Point point) const {
        auto& p = obj.transform().position;
        auto shift = offset(obj);
        p.x = 160 + point.x * 10 - shift.x;
        p.y = originY - point.y * 10 - shift.y;
    }
    Status start(Runtime& runtime, Scenes& scenes) {
        return scenes.each<Components::View2D>(
            runtime, [&](unsigned index, Object& obj, const auto& settings) -> Status {
                if (camera >= 0 && settings.priority <= priority) return {};
                camera = int(index);
                priority = settings.priority;
                player = settings.player;
                originY = settings.originY;
                view.centre = position(obj);
                view.halfHeight = std::clamp(settings.halfHeight, .1f, 1000.f);
                cameraZ = settings.cameraZ;
                fov = settings.fov;
                sky = settings.sky;
                auto byte = [](float n) { return unsigned(255 * std::clamp(n, 0.f, 1.f) + .5f); };
                background = (byte(settings.r) << 16) | (byte(settings.g) << 8) | byte(settings.b);
                return {};
            });
    }
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands&) {
        time += dt;
        auto area = bounds(runtime, scenes);
        view.halfWidth = view.halfHeight * std::max(1, area.w) / std::max(1, area.h);
        return {};
    }
};
}
