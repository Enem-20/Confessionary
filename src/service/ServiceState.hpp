#pragma once

#include "ChurchInteraction.hpp"
#include "movement/MovementState.hpp"

namespace Gameplay {
struct ServiceState {
    struct Session {
        Service service;
        int owner{-1};
        Point centre{};
    };
    struct Booth {
        Point location;
        Barrier barrier;
        float range;
        unsigned session;
    };
    Scenes::Storage::List<Session, "Service"> sessions;
    Scenes::Storage::List<Booth, "Interactive"> booths;
    ChurchInteraction interaction;
    Point booth{};
    unsigned current{};
    MovementState::Actor* participant{};

    Service& service() { return sessions[current].service; }
    const Service& service() const { return sessions[current].service; }
    bool present() const { return sessions[current].owner >= 0; }
    Components::Spirituality* faith(Runtime& runtime, const Scenes& scenes) const {
        auto* obj = present() ? scenes.object(runtime, sessions[current].owner) : nullptr;
        return obj ? obj->getComponent<Components::Spirituality>() : nullptr;
    }
    unsigned nearest(const Scenes& scenes, unsigned object, Point point) const {
        for (int parent = int(object); parent >= 0; parent = scenes.parent(parent))
            for (unsigned i = 0; i < sessions.size(); ++i)
                if (sessions[i].owner == parent) return i;
        unsigned result = 0;
        for (unsigned i = 1; i < sessions.size(); ++i)
            if ((point - sessions[i].centre).length() < (point - sessions[result].centre).length())
                result = i;
        return result;
    }
    void select(MovementState::Actor* actor) {
        if (booths.size() == 1 && participant == actor && interaction.range >= 0) return;
        participant = actor;
        if (booths.empty()) return;
        auto point = actor ? actor->position() : Point{};
        const auto* closest = &booths.front();
        float distance = closest->barrier.distance(point);
        for (unsigned i = 1; i < booths.size(); ++i) {
            const auto& site = booths[i];
            float gap = site.barrier.distance(point);
            if ((gap <= site.range && distance > closest->range) ||
                ((gap <= site.range) == (distance <= closest->range) && gap < distance)) {
                closest = &site;
                distance = gap;
            }
        }
        current = closest->session;
        booth = closest->location;
        interaction.range = closest->range;
        interaction.booth = closest->barrier;
    }
};
}
