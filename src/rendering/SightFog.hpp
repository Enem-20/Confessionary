#pragma once

#include "components/Obstacle.hpp"
#include "components/SightFogOccluder.hpp"
#include <Alpha/Engine/SpriteLighting2D.hpp>

namespace Gameplay {
inline std::optional<Alpha::Engine::Occluder2D> sightFogFootprint(const Components::SightFogOccluder* fog,
                                                                 const Components::Obstacle* obstacle) {
    if (fog && !fog->enabled) return std::nullopt;
    const auto bounds = [](const auto& shape) -> std::optional<Alpha::Engine::Occluder2D> {
        if (!(shape.width > 0 && shape.height > 0)) return std::nullopt;
        return Alpha::Engine::Occluder2D{{shape.x, shape.y}, {shape.width * .5f, shape.height * .5f}};
    };
    if (fog && !fog->useObstacle) return bounds(*fog);
    if (obstacle) return bounds(*obstacle);
    return std::nullopt;
}

inline Alpha::Engine::SightMask2D sightMask(Alpha::Engine::GameObject& obj, const Components::Obstacle* obstacle) {
    const auto* fog = obj.getComponent<Components::SightFogOccluder>();
    const auto bounds = sightFogFootprint(fog, obstacle);
    if (fog) return {bounds, fog->opacity, fog->falloffDistance};
    return {bounds};
}
}
