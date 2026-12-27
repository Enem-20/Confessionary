#pragma once

#include "scene/ViewState.hpp"
#include <cstring>

namespace Gameplay {
template<class T, Alpha::Engine::Levels::ComponentName Name, bool Spatial = true, bool Enabled = true>
class ComponentWatch {
    static_assert(std::is_trivially_copyable_v<T>);
    struct Location {
        ViewState::SpriteOffset sprite;
        Point position, shift;
    };
    struct Empty {};
    struct Entry {
        Object* object;
        const T* component;
        bool active;
        [[no_unique_address]] std::conditional_t<Spatial, Location, Empty> location;
        alignas(T) unsigned char data[sizeof(T)];
    };
    Scenes::Storage::List<Entry, Name> entries_;

  public:
    void clear() { entries_.clear(); }
    bool capture(Object& object) {
        auto* component = object.getComponent<T>();
        if (!component) return true;
        if (entries_.size() == entries_.max_size()) return false;
        entries_.emplace_back();
        auto& entry = entries_.back();
        entry.object = &object;
        entry.component = component;
        entry.active = object.active();
        if constexpr (Spatial) {
            const auto& p = object.transform().position;
            auto sprite = ViewState::SpriteOffset::bind(object);
            entry.location = {sprite, {p.x, p.y}, sprite.read()};
        }
        std::memcpy(entry.data, component, sizeof(T));
        return true;
    }
    bool changed() const {
        for (const auto& entry : entries_) {
            if (entry.active != entry.object->active()) return true;
            if (!entry.active) continue;
            if constexpr (Spatial) {
                const auto& p = entry.object->transform().position;
                const auto& at = entry.location;
                if (!Coordinates::same(at.position, {p.x, p.y}) ||
                    !Coordinates::same(at.shift, at.sprite.read())) return true;
            }
            if (std::memcmp(entry.data, entry.component, sizeof(T))) return true;
        }
        return false;
    }
};
template<class T, Alpha::Engine::Levels::ComponentName Name, bool Spatial>
class ComponentWatch<T, Name, Spatial, false> {
  public:
    void clear() {}
    bool capture(Object&) { return true; }
    bool changed() const { return false; }
};
}
