#pragma once

#include "service/Procession.hpp"
#include "ChurchSpriteBindings.hpp"
#include "CharacterAnimation.hpp"
#include <bit>
#if !ALPHA_PS1
#include "ChurchShadows.hpp"
#endif

namespace Gameplay {
class ChurchSprites {
    using Runtime = Alpha::Engine::Runtime;
    using Status = Alpha::Engine::Status;
    using Object = Alpha::Engine::GameObject;
    using Material = Alpha::Engine::Material;
    using Rectangle = Alpha::Engine::Rectangle;

    using Batch = Alpha::Engine::SpriteBatch2D;
    ChurchSpriteLayout layout_;
    ChurchSpriteBindings bindings_;
    CharacterAnimation animation_;
    Batch batch_;
#if !ALPHA_PS1
    ChurchShadows shadows_;
#endif
  public:
    using Loader = Batch::Loader;
    void origin(float y) { layout_.origin(y); }
    void animate(MovementState& movement, const MovementState::Actor* focus, const MovementState::Actor* portrait, bool left) {
        animation_.update(bindings_.characters(), movement, focus, portrait, left);
    }
    bool prepare(ChurchLighting& lights) {
        return lights.load(batch_);
    }
    Status bind(const Scenes& scenes, Loader& loader, Object& obj, const Rectangle& shape,
                unsigned i, MovementState::Actor* actor) {
        using Alpha::Engine::fail;
        if (auto* art = obj.getComponent<Components::ChurchSprite>()) {
            auto image = loader.load(batch_, obj.getComponent<Material>());
            if (!image) return fail(image.error());
            if (actor) return bindings_.add(i, *image);
            return layout_.add(scenes, obj, shape, i, *art, *image);
        }

        return {};
    }

    bool portrait(Runtime& runtime, const Scenes& scenes, Region r, unsigned tint, float time) {
        if (!bindings_.sync(runtime, scenes, batch_, layout_)) return false;
        auto sheet = bindings_.sheet(animation_.selected);
        return !sheet || batch_.draw(sheet, r, tint, std::fmod(time, 3.f) < 2.45f ? 2 : 1, 8, false, false, 1,
                           {3, 1, 20, 18, 26, 36});
    }
    Status draw(Runtime& runtime, const Scenes& scenes, Region v, const ViewState& camera,
                MovementState& movement, ChurchLighting& lights, const Service& g, bool visitors, float faith, float time) {
        if (auto status = bindings_.sync(runtime, scenes, batch_, layout_); !status) return status;
#if ALPHA_PS1
        if (auto status = batch_.begin(runtime.draw(), v, camera.background); !status) return status;
#else
        if (auto status = batch_.begin(runtime, v, camera.background); !status) return status;
#endif
        float unit = v.h / (camera.view.halfHeight * 2);
        auto project = [&](Point pos) { return camera.view.project(pos, v.x, v.y, v.w, v.h); };
        layout_.refreshSprites(runtime, scenes, unit, movement.obstacleRevision, lights);
        auto origin = project({});
        int ox = int(origin.x * 256) + 128, oy = int(origin.y * 256) + 128;
        auto drawItem = [&](const ChurchSpriteLayout::Item& item, unsigned tint) {
            return batch_.draw(item.image, item.placement.project(ox, oy), tint);
        };
#if !ALPHA_PS1
        auto& fog = lights.fog();
        const bool fogEnabled = fog.enabled();
        if (fogEnabled) {
            for (const auto& item : layout_.items())
                if (item.visible && item.visionSurface && !drawItem(item, item.tint))
                    return Alpha::Engine::fail("Cannot draw church surfaces");
            if (!fog.draw(batch_.frame(), v, camera.view)) return Alpha::Engine::fail("Cannot draw sight fog");
        }
#endif
        for (auto& item : layout_.items()) {
            if (!item.visible) continue;
#if !ALPHA_PS1
            const auto centre = layout_.centre(item);
            if (item.casts)
                shadows_.add(item.image.source, centre, item.extent(), 0, false, item.fallback);
            if (fogEnabled) {
                if (item.visionSurface) continue;
                const Point foot = centre - Point{0, item.extent().y * .5f};
                const auto darkness = item.fogFootprint
                    ? fog.darkness(foot, {centre + item.fogFootprint->centre, item.fogFootprint->half})
                    : fog.darkness(foot);
                const unsigned shade = unsigned((1 - darkness) * 255 + .5f);
                if (!drawItem(item, Alpha::Engine::detail::modulate(item.tint, shade * 0x010101)))
                    return Alpha::Engine::fail("Cannot draw church props");
                continue;
            }
#endif
            if (!drawItem(item, item.tint)) return Alpha::Engine::fail("Cannot draw church");
        }
#if !ALPHA_PS1
        for (const auto& sprite : bindings_.characters()) {
            const auto* current = movement.find(sprite.index);
            if (!current) continue;
            auto& actor = *current;
            auto* obj = scenes.object(runtime, sprite.index);
            if (obj && obj->getComponent<Components::ShadowCaster>() && actor.active && !actor.paused)
                shadows_.add(sprite.image.source, actor.position() + Procession::figureOffset, Procession::figureSize,
                             unsigned(sprite.stride), sprite.left);
        }
        shadows_.update(runtime.resources(), runtime.assetRevision(), lights);
#endif
        auto actors = [&] {
            auto players = [&](auto&& figure) {
                for (const auto& sprite : bindings_.characters()) {
                    auto* current = movement.find(sprite.index);
                    if (!current) continue;
                    auto& actor = *current;
                    if (!actor.active || actor.paused) continue;
                    figure(sprite.image, actor.position(), int(sprite.stride), sprite.left, 0xffffff, 1.f);
                }
            };
            if (!Procession::draw(batch_, v, camera.view, lights, g, bindings_.sheet(animation_.selected), visitors, players)) return false;
            for (auto& effect : g.spirit.effects) {
                if (effect.site < 0) continue;
                auto& site = g.sites[effect.site];
                if (!lights.visible(site.position)) continue;
                bool cup = effect.kind == 2 || effect.kind == 3;
                const auto image = bindings_.relic(cup);
                if (!image) continue;
                auto c = project(site.position);
                int w = int(unit * (cup ? .62f : .875f)), h = int(unit * (cup ? .87f : 1.125f));
                if (!batch_.draw(image, {int(c.x) - w / 2, int(c.y) - h / 2, w, h},
                                 effect.amount < 0 ? 0xff4240 : 0xffffff, 0, 1, false,
                                 site.wall && effect.amount < 0))
                    return false;
            }
            return true;
        };
        if (!lights.draw(batch_, v, camera.view, g.spirit.value(faith) * .01f, g.config.brightness, time,
                         actors))
            return Alpha::Engine::fail("Cannot draw church lights");
        return {};
    }
};
}
