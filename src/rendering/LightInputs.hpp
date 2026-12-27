#pragma once

#include "components/Candle.hpp"
#include "components/LightingStyle.hpp"
#include "components/Obstacle.hpp"
#include "components/PointLight.hpp"
#include "components/SightFogOccluder.hpp"
#include "components/Vision.hpp"
#include "components/WindowLight.hpp"
#include "scene/ComponentWatch.hpp"
#include <Alpha/Engine/SpriteLighting2D.hpp>

namespace Gameplay {
class LightInputs {
    ComponentWatch<Components::LightingStyle, "LightingStyle", false> styles_;
    ComponentWatch<Components::Vision, "Vision", false> eyes_;
    ComponentWatch<Components::WindowLight, "WindowLight"> windows_;
    ComponentWatch<Components::Candle, "Candle"> candles_;
    ComponentWatch<Components::PointLight, "PointLight"> points_;
    ComponentWatch<Components::Obstacle, "RigidBody2D"> rigid_;
    [[no_unique_address]] ComponentWatch<Components::SightFogOccluder, "SightFogOccluder", true,
                                         Alpha::Engine::SpriteLighting2D::tracksOcclusion> fog_;
    unsigned long long revision_{~0ull};
    unsigned focus_{}, obstacleRevision_{};
    float originY_{};

    auto visit(auto fn) {
        return fn(styles_, eyes_, windows_, candles_, points_, fog_);
    }

  public:
    bool changed(unsigned long long revision, unsigned focus, float originY, unsigned obstacles) {
        return revision != revision_ || focus != focus_ || originY != originY_ ||
            obstacles != obstacleRevision_ || rigid_.changed() ||
            visit([](const auto&... watch) { return (watch.changed() || ...); });
    }
    void clear() {
        revision_ = ~0ull;
        rigid_.clear();
        visit([](auto&... watch) { (watch.clear(), ...); });
    }
    bool capture(Object& obj) {
        if (obj.getComponent<Components::RigidBody2D>() && !rigid_.capture(obj)) return false;
        return visit([&](auto&... watch) { return (watch.capture(obj) && ...); });
    }
    void commit(unsigned long long revision, unsigned focus, float originY, unsigned obstacles) {
        obstacleRevision_ = obstacles;
        revision_ = revision;
        focus_ = focus;
        originY_ = originY;
    }
};
}
