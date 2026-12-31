#pragma once
#include "GameSession.hpp"
#include "scene/ViewState.hpp"
#include <cmath>

namespace Mobile {
// Run after the authored follower, before visibility, lights and sprites.
// ViewSystem restores the authored 2D centre every frame, so peeking never
// feeds back into the follow target or changes positions saved with the game.
struct CameraControl {
    static constexpr auto phase = Gameplay::between<Gameplay::FramePhase::Camera, Gameplay::Phases::Vision>();
    Gameplay::Point peek{};

    Status start(Gameplay::Runtime&, Gameplay::Scenes&) {
        peek = {};
        return {};
    }
    Status update(Gameplay::Runtime& runtime, Gameplay::Scenes& scenes, float dt,
                  const Gameplay::Commands&, Gameplay::ViewState& state) {
        const auto axis = controls().camera();
        if (state.camera >= 0) {
            if (axis == Gameplay::Point{} && peek == Gameplay::Point{}) return {};
            peek = peek.lerp(axis, 1.f - std::exp(-15.f * dt));
            if (axis == Gameplay::Point{} && peek.dot(peek) < .000004f) peek = {};
            auto& view = state.view;
            view.centre = view.centre + Gameplay::Point{view.halfWidth * .45f * peek.x,
                                                       view.halfHeight * .45f * peek.y};
        } else if (axis != Gameplay::Point{} && dt > 0) {
            const int index = scenes.camera(runtime);
            auto* eye = index < 0 ? nullptr : scenes.object(runtime, unsigned(index));
            if (eye) orbit(eye->transform(), axis, dt);
        }
        return {};
    }
private:
    // Keep the scene origin in view while orbiting the model. Retain the
    // initial framing instead of snapping to a new direction on first use.
    static void orbit(Alpha::Engine::Transform& eye, Gameplay::Point axis, float dt) {
        auto& p = eye.position;
        auto& angles = eye.rotation;
        const float radius = std::sqrt(p.x*p.x + p.y*p.y + p.z*p.z);
        constexpr float radians = .01745329252f;
        const float yaw = -axis.x * 100.f * dt;
        const float pitch = std::clamp(angles.x + axis.y * 72.f * dt, -80.f, 80.f);
        if (radius > .001f) {
            const float azimuth = std::atan2(p.x, p.z) + yaw*radians;
            const float elevation = std::clamp(std::asin(std::clamp(p.y / radius, -1.f, 1.f)) -
                                                (pitch - angles.x)*radians, -1.55f, 1.55f);
            const float horizontal = radius * std::cos(elevation);
            p = {horizontal * std::sin(azimuth), radius * std::sin(elevation), horizontal * std::cos(azimuth)};
        }
        angles.y = std::remainder(angles.y + yaw, 360.f);
        angles.x = pitch;
    }
};
}
