#pragma once

#include "components/Boundary.hpp"
#include "components/Candle.hpp"
#include "components/ChurchSprite.hpp"
#include "components/LightingStyle.hpp"
#include "components/Obstacle.hpp"
#include "components/PointLight.hpp"
#include "components/ShadowCaster.hpp"
#include "components/Vision.hpp"
#include "components/WindowLight.hpp"
#include "scene/Viewport.hpp"
#include "scene/SceneTypes.hpp"
#include <Alpha/Engine/CameraProjection2D.hpp>
#include <Alpha/Engine/SceneLights2D.hpp>
#include <Alpha/Engine/LightShader2D.hpp>
#include "SightFog.hpp"
#include <stdio.h>

namespace Gameplay {
class ChurchLighting {
    using Batch = Alpha::Engine::SpriteBatch2D;
    static constexpr unsigned capacity = std::max(Alpha::Engine::GameLimits::objects + 2,
        Scenes::Storage::capacity("Candle") + Scenes::Storage::capacity("PointLight"));
    static unsigned rgb(int r, int g, int b) {
        auto channel = [](int value) { return unsigned(std::clamp(value, 0, 255)); };
        return channel(r) << 16 | channel(g) << 8 | channel(b);
    }
    struct Style {
        const Components::LightingStyle& profile;
        float brightness, faith, time;
        std::string_view shader;
        Alpha::Engine::Vec3 ambient() const {
            const auto& color = profile.ambient;
            const float gain = brightness * (color.intensity + color.faithGain * faith);
            return {color.red * gain, color.green * gain, color.blue * gain};
        }
        float overlayFrame() const { return std::floor(time * 20.f); }
        float lanternStrength() const { return brightness * profile.lantern.intensity; }
        std::string_view lightShader() const { return profile.useShader ? shader : std::string_view{}; }
        Alpha::Engine::LightSettings2D lighting() const {
            const auto& s = profile.shadows;
            const auto& l = profile.lantern;
            return {{{s.lightOpacity, s.lightEmitterRadius}, s.windowSpread},
                    {s.lanternOpacity, s.lanternEmitterRadius},
                    {l.red, l.green, l.blue}, l.radius, l.innerRadius};
        }
        unsigned coneColor() const { return 0x887451; }
        float coneGain() const { return brightness * (.24f + .2f * faith); }
        const auto& dust() const { return profile.dust; }
    };
    struct Candle {
        Point at;
        float intensity;
        int seed;
    };
    struct PointLight {
        Point at;
        unsigned color;
        float intensity, faithGain, radius, innerRadius;
    };
    Components::LightingStyle profile_;
    Scenes::Storage::List<Candle, "Candle"> candles_;
    Scenes::Storage::List<PointLight, "PointLight"> points_;
    static constexpr unsigned shaftLimit = 24;
    Alpha::Engine::SceneLights2D<capacity>::WithShaftCapacity<shaftLimit> field_;
    [[no_unique_address]] Alpha::Engine::SpriteLighting2D surfaces_;
    [[no_unique_address]] Alpha::Engine::LightShader2D shader_;
    Point direction_{-1, 0}, pointer_{}, lantern_{};
    bool usingStick_{};
    float faith_{-1}, brightness_{-1};

  public:
    Components::Vision vision;
    Point booth{};
    void setStyle(Components::LightingStyle profile) {
        auto unit = [](float value) { return std::clamp(value, 0.f, 1.f); };
        auto& a = profile.ambient;
        a.red = unit(a.red);
        a.green = unit(a.green);
        a.blue = unit(a.blue);
        a.intensity = std::max(0.f, a.intensity);
        a.faithGain = std::max(0.f, a.faithGain);
        auto& l = profile.lantern;
        l.red = unit(l.red);
        l.green = unit(l.green);
        l.blue = unit(l.blue);
        l.intensity = std::max(0.f, l.intensity);
        l.radius = std::max(.01f, l.radius);
        l.innerRadius = std::clamp(l.innerRadius, 0.f, l.radius);
        auto& shadows = profile.shadows;
        shadows.lightOpacity = unit(shadows.lightOpacity);
        shadows.lanternOpacity = unit(shadows.lanternOpacity);
        shadows.lightEmitterRadius = std::max(0.f, shadows.lightEmitterRadius);
        shadows.lanternEmitterRadius = std::max(0.f, shadows.lanternEmitterRadius);
        shadows.windowSpread = std::max(0.f, shadows.windowSpread);
        profile.candleRadius = std::max(.01f, profile.candleRadius);
        profile.candle.intensity = std::max(0.f, profile.candle.intensity);
        profile.candle.faithGain = std::max(0.f, profile.candle.faithGain);
        profile.candle.glow = std::max(0.f, profile.candle.glow);
        profile.dust.count = std::min(24u, profile.dust.count);
        profile.dust.brightness = std::max(0.f, profile.dust.brightness);
        profile_ = profile;
        brightness_ = -1;
    }
    void refreshMaterial(const Alpha::Engine::Runtime& runtime) {
        char path[64];
        shader_.select(runtime, profile_.useShader, profile_.shaderPreset, [&](unsigned preset) {
            if (!preset) return "materials/church-light.mat";
            sprintf(path, "materials/church-light-%u.mat", preset);
            return static_cast<const char*>(path);
        });
    }
    void setBooth(Point point) {
        booth = point;
    }
  private:
    static bool shafts(Alpha::Engine::GameObject& obj, Point position, auto&& emit) {
        if (auto* window = obj.getComponent<Components::WindowLight>();
            window && window->enabled && window->intensity > 0) {
            auto sill = position + Point{window->x, window->y};
            const unsigned short panes = std::clamp(window->panes, 1, 8);
            const float pane = window->width / panes;
            const unsigned color = rgb(window->red, window->green, window->blue);
            for (unsigned mask = unsigned(std::max(0, window->openingMask)); mask; mask >>= 1) {
                if (mask & 1)
                    for (unsigned short i = 0; i < panes; ++i) {
                        const float offset = i - (panes - 1) * .5f;
                        const float gain = std::abs(offset) <= .5f ? 1.f : std::max(0.f, window->sideIntensity);
                        if (!emit({sill + Point{offset * pane, 0}, window->slope, window->drop,
                                           pane * window->beamWidth, window->intensity * gain,
                                           color, window->height, i, panes}))
                            return false;
                    }
                sill.x += window->spacing;
            }
        }
        return true;
    }

  public:
    struct Budget {
        unsigned beams{}, obstacles{}, candles{}, points{};
    };

    bool accepts(Alpha::Engine::GameObject& obj, Point position, Budget& budget) const {
        if (!shafts(obj, position, [&](Alpha::Engine::LightShaft2D beam) {
                return beam.valid() && ++budget.beams <= shaftLimit;
            })) return false;
        if (auto* candle = obj.getComponent<Components::Candle>();
            candle && candle->enabled && candle->brightness > 0 && ++budget.candles > candles_.max_size()) return false;
        if (auto* light = obj.getComponent<Components::PointLight>();
            light && light->enabled && ++budget.points > points_.max_size()) return false;
        if (obj.getComponent<Components::Boundary>()) return true;
        const auto* block = obj.getComponent<Components::Obstacle>();
        return !block || (block->width >= 0 && block->height >= 0 && ++budget.obstacles <= capacity);
    }

    bool bind(Alpha::Engine::GameObject& obj, Point position) {
        if (!shafts(obj, position, [&](Alpha::Engine::LightShaft2D beam) { return field_.shaft(beam); })) return false;
        if (auto* candle = obj.getComponent<Components::Candle>();
            candle && candle->enabled && candle->brightness > 0) {
            if (candles_.size() == candles_.max_size()) return false;
            candles_.push_back({position + Point{candle->x, candle->y}, candle->brightness, candle->seed});
        }
        if (auto* light = obj.getComponent<Components::PointLight>(); light && light->enabled) {
            const auto radius = std::max(.01f, light->radius);
            if (points_.size() == points_.max_size()) return false;
            points_.push_back({position + Point{light->x, light->y}, rgb(light->red, light->green, light->blue),
                               std::max(0.f, light->intensity), std::max(0.f, light->faithGain), radius,
                               std::clamp(light->innerRadius, 0.f, radius)});
        }
        if (obj.getComponent<Components::Boundary>()) return true;
        const auto* block = obj.getComponent<Components::Obstacle>();
        Alpha::Engine::Occluder2D bounds{};
        if (block) bounds = {{block->x, block->y}, {block->width * .5f, block->height * .5f}};
        bool casts = block && obj.getComponent<Components::ShadowCaster>();
        return surfaces_.bind(field_, position, block ? &bounds : nullptr, casts, [&] {
            return std::pair{obj.getComponent<Components::ChurchSprite>() != nullptr, sightMask(obj, block)};
        });
    }
    auto& surfaces() { return surfaces_; }
    unsigned geometryRevision() const { return surfaces_.revision(); }
    void finishShadows(const Alpha::Engine::Runtime& runtime, auto actors) {
        surfaces_.finish(runtime, field_, actors);
    }
    void clear() {
        candles_.clear();
        points_.clear();
        field_.clear();
        field_.clearObstacles();
        vision = {};
        surfaces_.clear();
    }
    bool configure() {
        surfaces_.configure(vision.occlusionOpacity, vision.occlusionSoftness);
        return field_.configure(vision.angle, vision.radius, vision.near, vision.peripheral);
    }
    bool load(Batch& batch) {
        return field_.load(batch, vision.angle, vision.radius, vision.near, vision.peripheral);
    }
    void aim(Point p, const Alpha::Engine::CameraProjection2D& camera, Region area, Point aim,
             Alpha::Engine::PointerInput input, bool tracking) {
        Point origin = p + Point{0, vision.eye};
        surfaces_.aim(origin);
        lantern_ = p + Point{profile_.lantern.x, profile_.lantern.y};
        Point pointer{input.x, input.y};
        if (tracking && aim.dot(aim) > .05f) {
            usingStick_ = true;
            direction_ = aim * (1.f / aim.length());
        } else if (pointer != pointer_)
            usingStick_ = false;
        pointer_ = pointer;
        if (tracking && !usingStick_ && input.hover && area.hit(pointer.x, pointer.y)) {
            auto at = camera.project(origin, area.x, area.y, area.w, area.h);
            Point delta{pointer.x - at.x, at.y - pointer.y};
            if (delta.dot(delta) > 1.f) direction_ = delta * (1.f / delta.length());
        }
        field_.aim(origin, direction_);
    }
    Point direction() const { return direction_; }
    bool left() const { return direction_.x < 0; }
    bool visible(Point p) const {
        return field_.visible(p);
    }
    unsigned sightTint(Point p, unsigned tint) const { return surfaces_.tint(p, tint); }
    static unsigned tint(unsigned color) { return decltype(field_)::tint(color, 0x8e849e); }
    bool draw(Batch& batch, Region area, const Alpha::Engine::CameraProjection2D& camera, float faith,
              float brightness, float time, auto&& actors) {
        if (faith_ != faith || brightness_ != brightness) {
            field_.clearSources();
            const auto& candle = profile_.candle;
            const auto color = rgb(candle.red, candle.green, candle.blue);
            for (auto& c : candles_)
                if (!field_.add(c.at, color, c.intensity * brightness * (candle.intensity + candle.faithGain * faith),
                                profile_.candleRadius, 0, {}, -1,
                                {0xf4a747, 0xffdb73, c.intensity * candle.glow, float(c.seed)}))
                    return false;
            for (const auto& light : points_)
                if (!field_.add(light.at, light.color, brightness * (light.intensity + light.faithGain * faith),
                                light.radius, light.innerRadius))
                    return false;
            faith_ = faith;
            brightness_ = brightness;
        }
        const Style style{profile_, brightness, faith, time, shader_.name()};
        return field_.draw(batch, area, camera, lantern_, style, actors);
    }
};
}
