#pragma once

#include "components/Obstacle.hpp"
#include "movement/Controller.hpp"
#include "scene/ViewState.hpp"

namespace Gameplay {
class Obstacles {
    struct Entry {
        unsigned index{};
        Alpha::Engine::Physics::ObstacleBody2D body;
        Object* object{};
        const Components::Obstacle* shape{};
        ViewState::SpriteOffset sprite;
        Point pixel{}, shift{}, offset{}, size{};
        bool capsule{}, live{};

        void release(Physics::World& world) {
            if (live) body.release(world);
            live = false;
        }

        bool sync(Physics::World& world, unsigned& revision) {
            const auto& p = object->transform().position;
            const auto displacement = sprite.read();
            if (live && Coordinates::same(pixel, {p.x, p.y}) && Coordinates::same(shift, displacement) &&
                Coordinates::same(offset, {shape->x, shape->y}) && Coordinates::same(size, {shape->width, shape->height}) &&
                capsule == shape->capsule) return true;
            const Point extent{shape->width, shape->height};
            auto position = Coordinates::physics(Point{p.x, p.y} + displacement, {shape->x, shape->y});
            if (!body.set(world, position, extent, shape->capsule)) return false;
            pixel = {p.x, p.y};
            shift = displacement;
            offset = {shape->x, shape->y};
            size = extent;
            capsule = shape->capsule;
            ++revision;
            live = true;
            return true;
        }
    };
    Scenes::Storage::Indexed<Entry, "Obstacle"> entries_;
    unsigned long long membership_{};
    bool initialized_{};

    static const Components::Obstacle* shape(Object* object) {
        if (!object || object->getComponent<Components::RigidBody2D>()) return nullptr;
        return object->getComponent<Components::Obstacle>();
    }

    Status refresh(Runtime& runtime, Scenes& scenes) {
        entries_.eraseIf([&](Entry& entry) {
            if (shape(scenes.object(runtime, entry.index))) return false;
            entry.release(scenes.physics.plane());
            return true;
        });
        for (unsigned i = 0; i < scenes.objectCount(); ++i) {
            auto* obj = scenes.object(runtime, i);
            auto* obstacle = shape(obj);
            if (!obstacle) continue;
            auto* entry = entries_.find(i);
            if (!entry) {
                Entry item{};
                item.index = i;
                if (!entries_.append(item)) return fail("Obstacle storage exhausted");
                entry = &entries_.back();
            }
            entry->object = obj;
            entry->shape = obstacle;
            entry->sprite = ViewState::SpriteOffset::bind(*obj);
        }
        return {};
    }

public:
    Status sync(Runtime& runtime, Scenes& scenes, unsigned& changes) {
        auto& world = scenes.physics.plane();
        const auto revision = runtime.membershipRevision();
        if (!revision) return fail(revision.error());
        if (!initialized_ || membership_ != *revision) {
            if (auto result = refresh(runtime, scenes); !result) return result;
            membership_ = *revision;
            initialized_ = true;
            ++changes;
        }
        bool added = false;
        for (auto& entry : entries_) {
            if (!entry.object->active()) {
                if (entry.live) ++changes;
                entry.release(world);
            } else if (!entry.live) added = true;
            else if (!entry.sync(world, changes)) return fail("Cannot update obstacle");
        }
        if (added) for (auto& entry : entries_)
            if (!entry.live && entry.object->active() && !entry.sync(world, changes)) return fail("Cannot create obstacle");
        return {};
    }
};
}
