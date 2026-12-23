#pragma once

#include "Procession.hpp"
#include "MovementState.hpp"
#include "ViewState.hpp"
#include <bit>
#if !ALPHA_PS1
#include "ChurchShadows.hpp"
#endif

namespace Gameplay {
struct ChurchPosition {
    Point position, offset;

    static ChurchPosition read(Alpha::Engine::GameObject& obj) {
        const auto& p = obj.transform().position;
        auto* art = obj.getComponent<Components::ChurchSprite>();
        return {{p.x, p.y}, art ? Point{art->dx, art->dy} : Point{}};
    }
    bool operator==(const ChurchPosition& other) const {
        auto same = [](float a, float b) { return std::bit_cast<unsigned>(a) == std::bit_cast<unsigned>(b); };
        return same(position.x, other.position.x) && same(position.y, other.position.y) &&
               same(offset.x, other.offset.x) && same(offset.y, other.offset.y);
    }
    Point centre(float originY) const {
        auto p = position + offset;
        return {(p.x - 160) / 10, (originY - p.y) / 10};
    }
};

class ChurchSprites {
    using Runtime = Alpha::Engine::Runtime;
    using Status = Alpha::Engine::Status;
    using Object = Alpha::Engine::GameObject;
    using Material = Alpha::Engine::Material;
    using Rectangle = Alpha::Engine::Rectangle;

    using Batch = Alpha::Engine::SpriteBatch2D;
    struct Item {
        unsigned index{};
        Batch::Image image;
        ChurchPosition position;
        float width, height;
        unsigned tint;
        float depth{};
        Batch::Placement placement{};
#if !ALPHA_PS1
        bool casts{}, visionSurface{};
        std::optional<Alpha::Engine::Occluder2D> fallback;
        std::optional<Alpha::Engine::Occluder2D> fogFootprint;
#endif
    };

    struct Character {
        MovementState::Actor* actor;
        Batch::Image image;
        float stride{};
        bool left{};
#if !ALPHA_PS1
        bool casts{};
#endif
    };
    Scenes::Storage::List<Character, "Movement"> characters_;
    Batch batch_;
#if !ALPHA_PS1
    ChurchShadows shadows_;
#endif
    Batch::Image relic_[2]{}, sheet_;
    Alpha::Engine::GameList<Item, Alpha::Engine::GameLimits::objects> items_;
    float unit_{}, originY_{};

    float sortKey(Object& o) const {
        auto* layer = o.getComponent<Components::ChurchSprite>();
        float order = layer ? float(layer->order) : 0;
        if (auto* shape = o.getComponent<Components::Obstacle>()) {
            if (order > 0)
                return 100 - (ChurchPosition::read(o).centre(originY_).y + shape->y) + .0001f * order;
        }
        return order;
    }

    float spriteDepth(Runtime& runtime, const Scenes& scenes, Object& obj, unsigned index) const {
        float depth = sortKey(obj);
        if (int parent = scenes.parent(index); parent >= 0) {
            auto* owner = scenes.object(runtime, parent);
            if (owner && owner->getComponent<Components::Obstacle>() &&
                !obj.getComponent<Components::Obstacle>())
                depth = sortKey(*owner) + depth * .0001f;
        }
        return depth;
    }

    void sortSprites() {
        for (unsigned i = 1; i < items_.size(); ++i)
            for (auto j = i; j && items_[j].depth < items_[j - 1].depth; --j)
                std::swap(items_[j], items_[j - 1]);
    }

    void refreshSprites(Runtime& runtime, const Scenes& scenes, float unit) {
        const bool resized = unit_ != unit;
        bool reorder = false;
        for (auto& item : items_) {
            auto* obj = scenes.object(runtime, item.index);
            if (!obj) continue;
            item.image.refresh(obj->getComponent<Material>());
            auto position = ChurchPosition::read(*obj);
            if (position != item.position) {
                item.position = position;
                auto depth = spriteDepth(runtime, scenes, *obj, item.index);
                reorder |= depth != item.depth;
                item.depth = depth;
            } else if (!resized) {
                continue;
            }
            item.placement.prepare(position.centre(originY_), item.width, item.height, unit);
        }
        if (reorder) sortSprites();
        unit_ = unit;
    }

  public:
    using Loader = Batch::Loader;
    void origin(float y) { originY_ = y; }
    void animate(const MovementState::Actor* focus, const MovementState::Actor* portrait, bool left) {
        for (auto& sprite : characters_) {
            auto& actor = *sprite.actor;
            if (&actor == portrait) sheet_ = sprite.image;
            if (!actor.active) continue;
            auto delta = actor.displacement;
            if (&actor == focus)
                sprite.left = left;
            else if (std::abs(delta.x) > .0001f)
                sprite.left = delta.x < 0;
            if (actor.paused)
                sprite.stride = 0;
            else if (!actor.walking())
                sprite.stride = 2;
            else {
                float step = delta.length() * 5 * (sprite.left == (delta.x < 0) ? 1.f : -1.f);
                sprite.stride = std::fmod(8.f + sprite.stride + step, 8.f);
            }
        }
    }
    bool hasPlayer() const { return bool(sheet_); }
    bool prepare(ChurchLighting& lights) {
        sortSprites();
        return lights.load(batch_);
    }
    Status bind(Runtime& runtime, const Scenes& scenes, Loader& loader, Object& obj, const Rectangle& shape,
                unsigned i, MovementState::Actor* actor) {
        using Alpha::Engine::fail;
        if (auto* art = obj.getComponent<Components::ChurchSprite>()) {
            auto image = loader.load(batch_, obj.getComponent<Material>());
            if (!image) return fail(image.error());
            if (actor) {
                if (!sheet_) sheet_ = *image;
                characters_.push_back({actor, *image});
#if !ALPHA_PS1
                characters_[characters_.size() - 1].casts = obj.getComponent<Components::ShadowCaster>() != nullptr;
#endif
            } else {
                if (auto* prop = obj.getComponent<Components::Relic>()) relic_[prop->chalice] = *image;
                auto depth = spriteDepth(runtime, scenes, obj, i);
                if (items_.size() == items_.max_size()) return fail("Too many sprites");
                unsigned rgb = unsigned(shape.r) << 16 | unsigned(shape.g) << 8 | shape.b;
                items_.push_back({i, *image, ChurchPosition::read(obj), (shape.width + art->dw) / 10,
                                  (shape.height + art->dh) / 10, ChurchLighting::tint(rgb), depth});
#if !ALPHA_PS1
                auto& item = items_[items_.size() - 1];
                item.casts = obj.getComponent<Components::ShadowCaster>() != nullptr;
                item.visionSurface = art->visionSurface;
                if (auto* obstacle = obj.getComponent<Components::Obstacle>())
                    item.fallback = Alpha::Engine::Occluder2D{{obstacle->x, obstacle->y},
                        {obstacle->width * .5f, obstacle->height * .5f}};
                if (auto* occluder = obj.getComponent<Components::SightFogOccluder>()) {
                    if (occluder->enabled && occluder->width > 0 && occluder->height > 0)
                        item.fogFootprint = Alpha::Engine::Occluder2D{{occluder->x, occluder->y},
                            {occluder->width * .5f, occluder->height * .5f}};
                } else item.fogFootprint = item.fallback;
#endif
            }
        }

        return {};
    }

    bool portrait(Region r, unsigned tint, float time) {
        return batch_.draw(sheet_, r, tint, std::fmod(time, 3.f) < 2.45f ? 2 : 1, 8, false, false, 1,
                           {3, 1, 20, 18, 26, 36});
    }
    Status draw(Runtime& runtime, const Scenes& scenes, Region v, const ViewState& camera,
                ChurchLighting& lights, const Service& g, bool visitors, float faith, float time) {
#if ALPHA_PS1
        if (auto status = batch_.begin(runtime.draw(), v, camera.background); !status) return status;
#else
        if (auto status = batch_.begin(runtime, v, camera.background); !status) return status;
#endif
        float unit = v.h / (camera.view.halfHeight * 2);
        auto project = [&](Point pos) { return camera.view.project(pos, v.x, v.y, v.w, v.h); };
        refreshSprites(runtime, scenes, unit);
        auto origin = project({});
        int ox = int(origin.x * 256) + 128, oy = int(origin.y * 256) + 128;
        auto drawItem = [&](const Item& item, unsigned tint) {
            return batch_.draw(item.image, item.placement.project(ox, oy), tint);
        };
#if !ALPHA_PS1
        auto& fog = lights.fog();
        const bool fogEnabled = fog.enabled();
        if (fogEnabled) {
            for (const auto& item : items_)
                if (item.visionSurface && !drawItem(item, item.tint))
                    return Alpha::Engine::fail("Cannot draw church surfaces");
            if (!fog.draw(batch_.frame(), v, camera.view)) return Alpha::Engine::fail("Cannot draw sight fog");
        }
#endif
        for (auto& item : items_) {
#if !ALPHA_PS1
            const auto centre = item.position.centre(originY_);
            if (item.casts)
                shadows_.add(item.image.source, centre, {item.width, item.height}, 0, false, item.fallback);
            if (fogEnabled) {
                if (item.visionSurface) continue;
                const Point foot = centre - Point{0, item.height * .5f};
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
        for (auto& sprite : characters_) {
            const auto& actor = *sprite.actor;
            if (sprite.casts && actor.active && !actor.paused)
                shadows_.add(sprite.image.source, actor.position() + Procession::figureOffset, Procession::figureSize,
                             unsigned(sprite.stride), sprite.left);
        }
        shadows_.update(runtime.resources(), runtime.assetRevision(), lights);
#endif
        auto actors = [&] {
            auto players = [&](auto&& figure) {
                for (auto& sprite : characters_) {
                    auto& actor = *sprite.actor;
                    if (!actor.active || actor.paused) continue;
                    figure(sprite.image, actor.position(), int(sprite.stride), sprite.left, 0xffffff, 1.f);
                }
            };
            if (!Procession::draw(batch_, v, camera.view, lights, g, sheet_, visitors, players)) return false;
            for (auto& effect : g.spirit.effects) {
                if (effect.site < 0) continue;
                auto& site = g.sites[effect.site];
                if (!lights.visible(site.position)) continue;
                bool cup = effect.kind == 2 || effect.kind == 3;
                if (!relic_[cup]) continue;
                auto c = project(site.position);
                int w = int(unit * (cup ? .62f : .875f)), h = int(unit * (cup ? .87f : 1.125f));
                if (!batch_.draw(relic_[cup], {int(c.x) - w / 2, int(c.y) - h / 2, w, h},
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
