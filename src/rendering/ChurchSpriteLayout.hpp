#pragma once

#include "ChurchLighting.hpp"
#include "scene/ViewState.hpp"

namespace Gameplay {
struct ChurchPosition {
    Point position, offset;

    static ChurchPosition read(Alpha::Engine::GameObject& obj, const Components::ChurchSprite* art) {
        const auto& p = obj.transform().position;
        return {{p.x, p.y}, art ? Point{art->dx, art->dy} : Point{}};
    }
    bool operator==(const ChurchPosition& other) const {
        return Coordinates::same(position, other.position) && Coordinates::same(offset, other.offset);
    }
    Point centre(float originY) const {
        auto p = position + offset;
        return Coordinates{originY}.world(p);
    }
};

class ChurchSpriteLayout {
    using Runtime = Alpha::Engine::Runtime;
    using Status = Alpha::Engine::Status;
    using Object = Alpha::Engine::GameObject;
    using Rectangle = Alpha::Engine::Rectangle;

    using Batch = Alpha::Engine::SpriteBatch2D;
  public:
    struct Item {
        unsigned index{};
        Batch::Image image;
        ChurchPosition position;
        Point dimensions, delta;
        int order;
        Point extent() const { return (dimensions + delta) * (1.f / Coordinates::pixelsPerUnit); }
        unsigned tint;
        float depth{};
        Object* object{};
        const Components::ChurchSprite* art{};
        bool visible{true};
        Batch::Placement placement{};
#if !ALPHA_PS1
        bool casts{}, visionSurface{};
        std::optional<Alpha::Engine::Occluder2D> fallback;
        std::optional<Alpha::Engine::Occluder2D> fogFootprint;
#endif
    };

  private:
#if !ALPHA_PS1
    unsigned geometryRevision_{};
#endif
    unsigned hierarchy_{}, obstacles_{};
    bool dirty_{true};
    Scenes::Storage::Objects<Item> items_;
    float unit_{}, originY_{};

    float sortKey(Object& o) const {
        auto* layer = o.getComponent<Components::ChurchSprite>();
        float order = layer ? float(layer->order) : 0;
        if (auto* shape = o.getComponent<Components::Obstacle>()) {
            if (order > 0)
                return 100 - (ChurchPosition::read(o, layer).centre(originY_).y + shape->y) + .0001f * order;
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
        auto items = items_.view();
        for (unsigned i = 1; i < items.size(); ++i)
            for (auto j = i; j && items[j].depth < items[j - 1].depth; --j)
                std::swap(items[j], items[j - 1]);
    }

  public:
    Status bind(Runtime& runtime, const Scenes& scenes, auto&& resolve) {
        dirty_ = true;
        for (auto& item : items_.view()) {
            auto* obj = scenes.object(runtime, item.index);
            item.object = obj;
            item.art = obj ? obj->getComponent<Components::ChurchSprite>() : nullptr;
            if (auto result = resolve(item.image, item.art ? obj : nullptr); !result) return result;
        }
        return {};
    }

    void refreshSprites(Runtime& runtime, const Scenes& scenes, float unit, unsigned obstacles,
                        [[maybe_unused]] const ChurchLighting& lights) {
#if !ALPHA_PS1
        const bool changed = geometryRevision_ != lights.geometryRevision();
        geometryRevision_ = lights.geometryRevision();
#endif
        const bool resized = unit_ != unit;
        bool reorder = dirty_ || hierarchy_ != scenes.hierarchyRevision() || obstacles_ != obstacles;
        hierarchy_ = scenes.hierarchyRevision();
        obstacles_ = obstacles;
        for (auto& item : items_.view()) {
            auto* obj = item.object;
            const bool wasVisible = item.visible;
            item.visible = item.art && item.image && obj->active();
            if (!item.visible) continue;
#if !ALPHA_PS1
            if (dirty_ || changed || !wasVisible) {
                item.casts = obj->getComponent<Components::ShadowCaster>() != nullptr;
                auto* obstacle = obj->getComponent<Components::Obstacle>();
                item.fallback = sightFogFootprint(nullptr, obstacle);
                item.fogFootprint = sightFogFootprint(obj->getComponent<Components::SightFogOccluder>(), obstacle);
            }
            item.visionSurface = item.art->visionSurface;
#endif
            const auto position = ChurchPosition::read(*obj, item.art);
            const Point delta{item.art->dw, item.art->dh};
            const bool moved = !wasVisible || position != item.position;
            if (item.order != item.art->order || moved) {
                item.order = item.art->order;
                item.position = position;
                reorder = true;
            }
            if (!moved && !resized && Coordinates::same(item.delta, delta)) continue;
            item.delta = delta;
            const auto size = item.extent();
            item.placement.prepare(position.centre(originY_), size.x, size.y, unit);
        }
        if (reorder) {
            for (auto& item : items_.view())
                if (item.visible) item.depth = spriteDepth(runtime, scenes, *item.object, item.index);
            sortSprites();
        }
        dirty_ = false;
        unit_ = unit;
    }

    void origin(float y) {
        if (y != originY_) {
            unit_ = 0;
            dirty_ = true;
            originY_ = y;
        }
    }
    auto items() const { return items_.view(); }
    Point centre(const Item& item) const { return item.position.centre(originY_); }

    Status add(const Scenes& scenes, Object& obj, const Rectangle& shape, unsigned i,
               const Components::ChurchSprite& art, const Batch::Image& image) {
        unsigned rgb = unsigned(shape.r) << 16 | unsigned(shape.g) << 8 | shape.b;
        if (!items_.append({i, image, ChurchPosition::read(obj, &art), {float(shape.width), float(shape.height)},
                          {art.dw, art.dh}, art.order, ChurchLighting::tint(rgb), 0, &obj, &art, false}, scenes.objectCount()))
            return Alpha::Engine::fail("Sprite storage exhausted");
        dirty_ = true;
        return {};
    }
};
}
