#pragma once

#include "components/ChurchSprite.hpp"
#include "components/SpriteOffset.hpp"
#include "Coordinates.hpp"
#include <Alpha/Engine/CameraProjection2D.hpp>
#include "SceneTypes.hpp"

namespace Gameplay {
struct ViewState {
    Alpha::Engine::CameraProjection2D view;
    unsigned background{};
    int camera{-1}, player{}, priority{};
    float originY{120}, cameraZ{}, fov{}, time{};
    bool sky{};

    struct SpriteOffset {
        const float *x{}, *y{};
        static SpriteOffset bind(Object& obj) {
            if (auto* sprite = obj.getComponent<Components::ChurchSprite>()) return {&sprite->dx, &sprite->dy};
            if (auto* sprite = obj.getComponent<Components::SpriteOffset>()) return {&sprite->dx, &sprite->dy};
            return {};
        }
        Point read() const { return x ? Point{*x, *y} : Point{}; }
    };
    static Point offset(Object& obj) { return SpriteOffset::bind(obj).read(); }
    Point position(Object& obj) const {
        const auto& p = obj.transform().position;
        auto shift = offset(obj);
        return Coordinates{originY}.world({p.x + shift.x, p.y + shift.y});
    }
    void place(Object& obj, Point point) const {
        auto& p = obj.transform().position;
        auto shift = offset(obj);
        auto pixel = Coordinates{originY}.pixels(point) - shift;
        p.x = pixel.x;
        p.y = pixel.y;
    }
};
}
