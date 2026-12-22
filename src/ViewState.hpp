#pragma once

#include "SceneTypes.hpp"

namespace Gameplay {
struct ViewState {
    Alpha::Engine::CameraProjection2D view;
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
};
}
