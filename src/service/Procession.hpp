#pragma once

#include "scene/Viewport.hpp"
#include "scene/SceneTypes.hpp"
#include <Alpha/Engine/CameraProjection2D.hpp>
#include "rendering/ChurchLighting.hpp"
#include "Service.hpp"

namespace Gameplay {
struct Procession {
    using Batch = Alpha::Engine::SpriteBatch2D;
    static constexpr Point figureSize{26.f / 16, 36.f / 16};
    static constexpr Point figureOffset{0, 17.f / 16};
    static bool draw(Batch& batch, Region v, const Alpha::Engine::CameraProjection2D& camera,
                     const ChurchLighting& lights, const Service& game, Batch::Image sheet, bool visitors,
                     auto&& players) {
        bool ok = true;
        float unit = v.h / (camera.halfHeight * 2);
        auto project = [&](Point p) { return camera.project(p, v.x, v.y, v.w, v.h); };
        auto draw = [&](Batch::Image image, Point at, int frame, bool flip, unsigned color, float opacity) {
            if (!image || opacity <= 0) return;
            auto spot = project(at);
            Region box{int(spot.x - figureSize.x * .5f * unit),
                       int(spot.y - (figureOffset.y + figureSize.y * .5f) * unit),
                       int(figureSize.x * unit + .5f), int(figureSize.y * unit + .5f)};
            ok &= batch.draw(image, box, color, frame, 8, flip, false, opacity);
        };

        auto figure = [&](Point at, int frame, bool flip, unsigned color, float opacity) {
            draw(sheet, at, frame, flip, lights.sightTint(at, color), opacity);
        };
        if (!visitors) {
            players(draw);
            return ok;
        }
        bool apparition = game.visitor == Visitor::Apparition;
        bool leaving = game.phase == Phase::Departing;
        float progress = game.phase == Phase::Arriving ? std::min(1.f, game.elapsed / Service::arrival) : 1.f;
        float fade = leaving ? std::min(1.f, game.elapsed / Service::departure) : 0.f;
        int walk = int(game.elapsed * 14) % 8;
        Point door = lights.booth + Point{.5f, -2.38f};
        Point head{-4, -.25f}, turn{door.x, head.y};
        float advance = apparition || leaving ? 1 : std::min(1.f, game.elapsed * 2);
        for (int i = 0; i < 2; i++) {
            auto at = head - Point{(i + 1 - advance) * 1.75f, 0};
            if (lights.visible(at))
                figure(at, advance < 1 ? walk : 2, false, 0x9ebfe0, i ? .8f * advance : .9f);
        }
        Point visitor = apparition       ? Point{10, 0} + (door - Point{10, 0}) * progress
                        : progress < .6f ? head + (turn - head) * (progress / .6f)
                                         : turn + (door - turn) * ((progress - .6f) / .4f);
        visitor.y += .4f * fade + (game.demon() ? .06f * (1 + std::sin(game.elapsed * 5)) : 0);
        if (lights.visible(visitor))
            figure(visitor, progress < 1 ? walk : 2, apparition, game.demon() ? 0xff5247 : 0x9ebfe0,
                   (1 - fade) * (apparition ? .8f : 1.f));
        players(draw);
        return ok;
    }
};
}
