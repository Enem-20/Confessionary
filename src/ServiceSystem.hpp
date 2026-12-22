#pragma once

#include "ChurchInteraction.hpp"
#include "MovementSystem.hpp"
#include <chrono>

namespace Gameplay {
struct ServiceSystem {
    using Dependencies = Uses<ViewSystem, MovementSystem>;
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
    MovementSystem::Actor* participant{};

    Service& service() { return sessions[current].service; }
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
    void select(MovementSystem::Actor* actor) {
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
    Status start(Runtime& runtime, Scenes& scenes, ViewSystem& view, MovementSystem& movement) {
        auto bind = [&](unsigned index, Object& obj, const Components::Service& config) -> Status {
            auto* spirit = obj.getComponent<Components::Spirituality>();
            auto seed = unsigned(std::chrono::steady_clock::now().time_since_epoch().count());
            sessions.emplace_back();
            auto& session = sessions.back();
            if (!spirit || !session.service.start(config, *spirit, seed + index + 37))
                return fail("Service requires Spirituality on the same object");
            session.owner = int(index);
            session.centre = view.position(obj);
            return {};
        };
        if (auto result = scenes.each<Components::Service>(runtime, bind); !result) return result;
        if (sessions.empty()) {
            sessions.emplace_back();
            return {};
        }
        auto result = scenes.each(runtime, [&](unsigned i, Object& obj) -> Status {
            if (auto* site = obj.getComponent<Components::TraceSite>()) {
                auto position = view.position(obj) + Point{site->x, site->y};
                auto& service = sessions[nearest(scenes, i, position)].service;
                if (!service.sites.try_push_back({position, site->kind, site->wall}))
                    return fail("Too many trace sites");
            }
            if (auto* target = obj.getComponent<Components::Interactive>()) {
                auto point = view.position(obj);
                auto* obstacle = obj.getComponent<Components::Obstacle>();
                auto shape = obstacle ? Barrier::from(point, *obstacle) : Barrier{point, {}};
                booths.push_back({point, shape, target->range, nearest(scenes, i, point)});
            }
            return {};
        });
        select(movement.focus(view.player));
        return result;
    }
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, ViewSystem& view,
                  MovementSystem& movement) {
        if (!present()) return {};
        for (auto& session : sessions) {
            auto* obj = scenes.object(runtime, session.owner);
            if (!obj || !obj->active()) continue;
            auto* spirit = obj->getComponent<Components::Spirituality>();
            if (!spirit) return fail("Missing Spirituality component");
            session.service.tick(dt, spirit->value);
        }
        if (participant && !participant->active) {
            participant->paused = false;
            service().inside = false;
            service().inspected = 0;
        }
        if (service().inside || service().inspected) return {};
        auto* focus = movement.focus(view.player);
        for (auto& actor : movement.actors) {
            if (!actor.active || actor.player < 0) continue;
            const auto& d = keys.forPlayer(actor.player).dialogue;
            if (d.enter || d.primary || d.inspect || d.click) {
                select(&actor);
                if (d.inspect || d.click || interaction.booth.distance(actor.position()) <= interaction.range)
                    return {};
            }
        }
        select(focus);
        return {};
    }
};
}
