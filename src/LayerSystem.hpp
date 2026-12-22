#pragma once

#include "DialogueSystem.hpp"
#include "PathSystem.hpp"
#include "SpriteSystem.hpp"

namespace Gameplay {
class LayerSystem {
    using Material = Alpha::Engine::Material;
    struct Sprite {
        unsigned index;
        float width, height, z;
    };
    std::vector<Sprite> sprites_;
    std::vector<unsigned> lights_;
    std::vector<Alpha::Engine::LightSource2D> sources_;
    Alpha::Engine::LightField2D lighting_;
    std::vector<unsigned> heightLayers_;
    Point mouse_{};

    static bool active(Scenes& scenes, Runtime& runtime, int index) {
        while (index >= 0) {
            auto* obj = scenes.object(runtime, index);
            if (!obj || !obj->active()) return false;
            auto* off = obj->getComponent<Components::Inactive>();
            if (off && off->value) return false;
            index = scenes.parent(index);
        }
        return true;
    }

    void backdrop(Canvas& canvas, const ViewSystem& world, const DialogueSystem& ui) const {
        auto v = canvas.area;
        if (!world.sky) {
            canvas.box(v, ui.viewport || ui.active() ? ui.background : world.background);
            return;
        }
        constexpr int bands = 128;
        for (int row = 0; row < bands; ++row) {
            int y = row * v.h / bands;
            int bottom = (row + 1) * v.h / bands;
            float altitude = (row + .5f) * 2 / bands - 1;
            auto color =
                Canvas::blend(0xd3dfd2, altitude < 0 ? 0x4479af : 0x54514c, std::sqrt(std::abs(altitude)));
            canvas.box({v.x, v.y + y, v.w, bottom - y}, color);
        }
    }

    void heightLayer(unsigned index, Canvas& canvas, Runtime& runtime, Scenes& scenes,
                     const ViewSystem& world) const {
        auto* item = scenes.object(runtime, index);
        if (!item || !active(scenes, runtime, index)) return;
        auto v = canvas.area;
        auto& t = Clips::terrain;
        auto p = world.position(*item);
        float unit = v.h / (2 * world.view.halfHeight);
        auto corner = world.view.project(p + Point{float(t.x), float(t.y + t.height)}, v.x, v.y, v.w, v.h);
        canvas.sprite({int(std::round(corner.x)), int(std::round(corner.y)), int(std::round(unit * t.width)),
                       int(std::round(unit * t.height))},
                      0xffffff, item->getComponent<Material>());
    }

    bool light(Runtime& runtime, Scenes& scenes, Region view, const ViewSystem& world) {
        using namespace Alpha::Engine;
        Vec3 ambient{};
        sources_.clear();
        for (auto i : lights_) {
            auto* obj = scenes.object(runtime, i);
            if (!obj || !active(scenes, runtime, i)) continue;
            auto p = world.position(*obj);
            if (auto* lamp = obj->getComponent<Components::Light2D>()) {
                if (lamp->kind == 4) {
                    ambient = {lamp->r * lamp->intensity, lamp->g * lamp->intensity,
                               lamp->b * lamp->intensity};
                    continue;
                }
                LightSource2D source{p,           lamp->r,     lamp->g, lamp->b, lamp->intensity,
                                     lamp->inner, lamp->radius};
                if (lamp->kind == 1) source.polygon = Clips::polygon;
                if (auto* fire = obj->getComponent<Components::Flicker>()) {
                    float n = flickerNoise(world.time * fire->rate + i, fire->secondary);
                    source.radius = std::clamp(source.radius + n * fire->radiusDelta, .1f, 50.f);
                    source.intensity = std::clamp(source.intensity + n * fire->intensityDelta, 0.f, 8.f);
                }
                sources_.push_back(source);
            }
            if (auto* cone = obj->getComponent<Components::LightCone>()) {
                auto d = mouse_ - world.view.project(p, view.x, view.y, view.w, view.h);
                auto a = std::atan2(-d.y, d.x) + cone->angleOffset * .01745329252f;
                sources_.push_back({p,
                                    1,
                                    1,
                                    1,
                                    .85f,
                                    .1f,
                                    cone->radius,
                                    {std::cos(a), std::sin(a)},
                                    std::cos(.5f * cone->width)});
            }
        }
        auto page = lighting_.render(view.w, view.h, world.view, ambient, sources_,
                                     !heightLayers_.empty() ? Clips::terrain : HeightField2D{});
        auto id = runtime.draw().bind(page);
        if (!id) return false;
        DrawCommand quad{};
        quad.points[0] = {short(view.x), short(view.y)};
        quad.points[1] = {short(view.x + view.w), short(view.y)};
        quad.points[2] = {short(view.x + view.w), short(view.y + view.h)};
        quad.points[3] = {short(view.x), short(view.y + view.h)};
        quad.color = 0xffffff;
        quad.surface.page = *id;
        quad.w = page.width;
        quad.h = page.height;
        return runtime.draw().submit(quad);
    }

  public:
    using Dependencies = Uses<ViewSystem, PathSystem, DialogueSystem, SpriteSystem>;
    Status start(Runtime& runtime, Scenes& scenes, ViewSystem& world, PathSystem&, DialogueSystem&,
                 SpriteSystem&) {
        using Alpha::Engine::Rectangle;
        auto bind = [&](unsigned i, Object& obj) -> Status {
            if (obj.getComponent<Components::Light2D>() || obj.getComponent<Components::LightCone>())
                lights_.push_back(i);
            auto* body = obj.getComponent<Rectangle>();
            if (!body) return {};
            auto* offset = obj.getComponent<Components::SpriteOffset>();
            if (obj.getComponent<Components::HeightLayer>())
                heightLayers_.push_back(i);
            else if (offset || world.camera >= 0)
                sprites_.push_back({i, (body->width + (offset ? offset->dw : 0)) * .1f,
                                    (body->height + (offset ? offset->dh : 0)) * .1f,
                                    offset ? offset->z : 0});
            else
                return {};
            return obj.removeComponent<Rectangle>();
        };
        if (auto status = scenes.each(runtime, bind); !status) return status;
        std::stable_sort(sprites_.begin(), sprites_.end(),
                         [](auto& a, auto& b) { return a.z == b.z ? a.width > b.width : a.z > b.z; });
        return {};
    }
    Status update(Runtime&, Scenes&, float, const Commands& keys, ViewSystem&, PathSystem&, DialogueSystem&,
                  SpriteSystem&) {
        const auto& input = keys.forPlayer(0).dialogue;
        mouse_ = {input.x, input.y};
        return {};
    }
    Status draw(Runtime& runtime, Scenes& scenes, ViewSystem& world, PathSystem& paths, DialogueSystem& ui,
                SpriteSystem& sprites) {
        if (sprites_.empty() && lights_.empty() && heightLayers_.empty() &&
            (world.camera < 0 || sprites.ready))
            return {};
        auto v = bounds(runtime, scenes);
        if (v.w < 2 || v.h < 2) return {};
        Canvas canvas(runtime.draw(), v, ui.font);
        if (!sprites.ready) backdrop(canvas, world, ui);
        if (!lights_.empty() && !light(runtime, scenes, v, world)) return fail("Lighting failed");
        for (auto i : heightLayers_)
            heightLayer(i, canvas, runtime, scenes, world);
        for (auto& item : sprites_) {
            if (world.fov > 0 && item.z <= world.cameraZ) continue;
            float unit = v.h / (2 * world.view.halfHeightAt(item.z, world.cameraZ, world.fov));
            auto* obj = scenes.object(runtime, item.index);
            if (!obj || !active(scenes, runtime, item.index)) continue;
            auto p = world.position(*obj);
            float width = item.width * unit, height = item.height * unit, angle = 0, offset = 0;
            if (obj->getComponent<Components::Pounce>()) {
                auto* path = paths.find(scenes, item.index);
                if (!path) return fail("Pounce requires FollowPath on this object or a parent");
                using Alpha::Engine::sampleCurve;
                float t = std::fmod(world.time, 1.f);
                p = path->position + Point{sampleCurve(Clips::shiftX, t), sampleCurve(Clips::shiftY, t)};
                width *= sampleCurve(Clips::stretchX, t);
                height *= sampleCurve(Clips::stretchY, t);
                angle = -sampleCurve(Clips::tilt, t) - path->angle;
            }
            if (auto* fire = obj->getComponent<Components::Campfire>())
                offset = float(Alpha::Engine::spriteFrame(
                    Clips::fire, world.time + fire->offset * Clips::duration, Clips::duration));
            auto c = world.view.projectAt(p, item.z, world.cameraZ, world.fov, v.x, v.y, v.w, v.h);
            auto* material = obj->getComponent<Material>();
            unsigned tint = obj->getComponent<Components::LitSprite>() ? lighting_.colorAt(p) : 0xffffff;
#if ALPHA_EDITOR || ALPHA_SCENE_SPRITES
            if (auto* clip = scenes.spriteClip(item.index)) {
                auto frame = clip->settings.index(clip->count,world.time);
                float scale = unit*.1f;
                canvas.ok &= clip->draw(runtime.draw(),frame,c.x,c.y,width/scale,height/scale,scale,
                                        angle+obj->transform().rotation.z,tint,0,{v.x,v.y,v.w,v.h});
                continue;
            }
#endif
            if (angle && c.x - width >= v.x && c.x + width < v.x + v.w && c.y - height >= v.y &&
                c.y + height < v.y + v.h && width <= 1023 && height <= 511) {
                Alpha::Engine::Transform transform{};
                transform.position = {c.x, c.y, 0};
                transform.rotation.z = angle;
                canvas.ok &=
                    runtime.draw().drawQuad(transform, width, height, tint, {}, {.material = material});
            } else {
                canvas.sprite({int(std::round(c.x - width / 2)), int(std::round(c.y - height / 2)),
                               int(std::round(width)), int(std::round(height))},
                              tint, material, offset);
            }
        }
        if (!canvas.ok) return fail("Sprite layer overflow");
        return {};
    }
};
}
