#pragma once

#include "components/CameraFollower.hpp"
#include <Alpha/Engine/CameraProjection2D.hpp>
#include <algorithm>
#include <cmath>

namespace Gameplay {
inline void followCamera(Alpha::Engine::CameraProjection2D& view, Alpha::Engine::Point2D target,
                         const Components::CameraFollower& settings, float dt) {
    using Mode = Components::CameraFollower::Mode;
    const auto mode = settings.followMode();
    float speed = settings.smoothSpeed;
    if (mode == Mode::DeadZone) {
        const auto delta = target - view.centre;
        const float zone = std::clamp(settings.deadZone, 0.f, 1.f);
        if (std::abs(delta.x) <= zone * view.halfWidth && std::abs(delta.y) <= zone * view.halfHeight)
            return;
        speed = settings.deadZoneSpeed;
    }
    const float weight = mode == Mode::Instant ? 1.f : std::clamp(speed * dt, 0.f, 1.f);
    view.centre = view.centre.lerp(target, weight);
}
}
