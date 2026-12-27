#pragma once

#include "scene/Viewport.hpp"
#include "scene/SceneTypes.hpp"
#include "movement/Controller.hpp"
#include <Alpha/Engine/CameraProjection2D.hpp>
#include <Alpha/Engine/DialogueInput.hpp>
#include "Service.hpp"

namespace Gameplay {
struct ChurchInteraction {
    Barrier booth;
    float range{-1};
    unsigned nearby{};
    bool clean{}, reachable{};

    void update(Service& service, Point p, const Alpha::Engine::CameraProjection2D& camera, Region area,
                Alpha::Engine::PointerInput pointer, auto&& visible) {
        reachable = booth.distance(p) <= range;
        nearby = 0;
        clean = false;
        float distance = service.config.reach;
        if (!service.inside)
            for (auto& item : service.spirit.effects)
                if (item.site >= 0) {
                    auto point = service.sites[item.site].position;
                    float gap = (point - p).length();
                    if (!visible(point)) continue;
                    if (pointer.click && !service.inspected) {
                        auto at = camera.project(point, area.x, area.y, area.w, area.h);
                        float unit = area.h / (2 * camera.halfHeight);
                        if (std::abs(at.x - pointer.x) < unit * .45f &&
                            std::abs(at.y - pointer.y) < unit * .56f)
                            service.inspect(item.id);
                    }
                    if (gap > service.config.reach) continue;
                    if (item.id == service.inspected) clean = true;
                    if (gap <= distance) {
                        distance = gap;
                        nearby = item.id;
                    }
                }
    }
};
}
