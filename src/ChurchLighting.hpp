#pragma once

#include "Input.hpp"
#include <Alpha/Engine/SceneLights2D.hpp>

namespace Gameplay {
class ChurchLighting {
    using Batch = Alpha::Engine::SpriteBatch2D;
    static constexpr unsigned capacity = Alpha::Engine::GameLimits::objects;
    struct Style {
        const Components::LightingStyle& profile;
        float brightness, faith, time;
        Alpha::Engine::Vec3 ambient() const {
            const auto& color = profile.ambient;
            const float gain = brightness * (color.intensity + color.faithGain * faith);
            return {color.red * gain, color.green * gain, color.blue * gain};
        }
        float overlayFrame() const { return std::floor(time * 20.f); }
        const char* lightShader() const { return profile.useShader ? "shaders/church-light.slang" : ""; }
        float lanternStrength() const { return brightness * profile.lantern.intensity; }
#if !ALPHA_PS1
        Alpha::Engine::DesktopLightSettings2D lighting() const {
            const auto& s = profile.shadows;
            const auto& l = profile.lantern;
            return {{{s.lightOpacity, s.lightEmitterRadius}, s.windowSpread},
                    {s.lanternOpacity, s.lanternEmitterRadius},
                    {l.red, l.green, l.blue}, l.radius, l.innerRadius};
        }
#endif
        unsigned coneColor() const { return 0x887451; }
        float coneGain() const { return brightness * (.24f + .2f * faith); }
        struct Dust {
            unsigned count = 7;
            float speed = .014f, variation = .018f, drift = .51f, shimmer = 1.4f;
            float size = .075f, spread = .065f, brightness = 230.f;
        };
        Dust dust() const { return {}; }
    };
    struct Candle {
        Point at;
        float intensity;
        int seed;
    };
    Components::LightingStyle profile_;
    Alpha::Engine::GameList<Candle, capacity> candles_;
    Alpha::Engine::SceneLights2D<capacity + 2>::WithShaftCapacity<24> field_;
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
        profile_ = profile;
        brightness_ = -1;
    }
    bool add(Point p, const Components::Obstacle& obstacle, bool casts) {
        return field_.obstacle(p + Point{obstacle.x, obstacle.y},
                               {obstacle.width * .5f, obstacle.height * .5f}, casts);
    }
    void setBooth(Point point) {
        if (booth != point) brightness_ = -1;
        booth = point;
    }
    bool bind(Alpha::Engine::GameObject& obj, Point position) {
        if (auto* window = obj.getComponent<Components::WindowLight>()) {
            auto sill = position + Point{window->x, window->y};
            const float pane = window->width / 3;
            for (unsigned mask = unsigned(std::max(0, window->openingMask)); mask; mask >>= 1) {
                if (mask & 1)
                    for (int i = -1; i <= 1; ++i)
                        if (!field_.shaft({sill + Point{i * pane, 0}, window->slope, window->drop,
                                           pane * .37f, window->intensity * (i == 0 ? 1.f : .82f),
                                           0xbadfff, window->height, static_cast<unsigned short>(i + 1), 3}))
                            return false;
                sill.x += window->spacing;
            }
        }
        if (auto* candle = obj.getComponent<Components::Candle>()) {
            Point offset =
                obj.getComponent<Components::Relic>() ? Point{-.5f / 16, 6.5f / 16} : Point{0, 13.5f / 16};
            if (!candles_.try_push_back({position + offset, candle->brightness, candle->seed})) return false;
        }
        if (auto* block = obj.getComponent<Components::Obstacle>()) {
            if (obj.getComponent<Components::Boundary>()) return true;
            bool casts = obj.getComponent<Components::ShadowCaster>() != nullptr;
#if !ALPHA_PS1
            casts &= obj.getComponent<Components::ChurchSprite>() == nullptr;
#endif
            return add(position, *block, casts);
        }
        return true;
    }
#if !ALPHA_PS1
    void spriteShadows(std::span<const Alpha::Engine::Occluder2D> shapes) { field_.spriteShadows(shapes); }
#endif
    bool load(Batch& batch) {
        return field_.load(batch, vision.angle, vision.radius, vision.near, vision.peripheral);
    }
    void aim(Point p, const Alpha::Engine::CameraProjection2D& camera, Region area, Point aim,
             Alpha::Engine::PointerInput input, bool tracking) {
        Point origin = p + Point{0, vision.eye};
        lantern_ = p + Point{0, .45f};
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
    bool left() const { return direction_.x < 0; }
    bool visible(Point p) const { return field_.visible(p); }
    static unsigned tint(unsigned color) { return decltype(field_)::tint(color, 0x8e849e); }
    bool draw(Batch& batch, Region area, const Alpha::Engine::CameraProjection2D& camera, float faith,
              float brightness, float time, auto&& actors) {
        if (faith_ != faith || brightness_ != brightness) {
            field_.clearSources();
            for (auto& c : candles_)
                if (!field_.add(c.at, 0xff802e, c.intensity * brightness * (.76f + .95f * faith), profile_.candleRadius, 0, {},
                                -1, {0xf4a747, 0xffdb73, c.intensity, float(c.seed)}))
                    return false;
            if (!field_.add(booth + Point{.35f, -1.35f}, 0xff9c5c, brightness * (.64f + .4f * faith), 4.5f,
                            .9f))
                return false;
            faith_ = faith;
            brightness_ = brightness;
        }
        return field_.draw(batch, area, camera, lantern_, Style{profile_, brightness, faith, time}, actors);
    }
};
}
