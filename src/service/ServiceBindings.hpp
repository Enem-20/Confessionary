#pragma once

#include "components/Interactive.hpp"
#include "components/Obstacle.hpp"
#include "components/TraceSite.hpp"
#include "movement/Controller.hpp"
#include "ServiceState.hpp"
#include "scene/ViewState.hpp"

namespace Gameplay {
class ServiceBindings {
    Scenes::Selection<Alpha::Engine::ComponentMatch::All, Components::Interactive> targets_;

public:
    enum class Scope { Enabled, All };
    static unsigned nearest(const Scenes& scenes, const ServiceState& state, unsigned object, Point point,
                            Scope scope = Scope::Enabled) {
        auto eligible = [&](unsigned i) { return scope == Scope::All || state.sessions[i].enabled; };
        if (state.sessions.size() == 1) return eligible(0) ? 0u : ~0u;
        for (int parent = int(object); parent >= 0; parent = scenes.parent(parent))
            for (unsigned i = 0; i < state.sessions.size(); ++i)
                if (state.sessions[i].owner == parent && eligible(i)) return i;
        unsigned result = ~0u;
        float best{};
        for (unsigned i = 0; i < state.sessions.size(); ++i) {
            if (!eligible(i)) continue;
            auto offset = point - state.sessions[i].centre;
            auto distance = offset.dot(offset);
            if (result == ~0u || distance < best) {
                best = distance;
                result = i;
            }
        }
        return result;
    }

    static Status bindSites(Runtime& runtime, Scenes& scenes, const ViewState& view, ServiceState& state) {
        for (unsigned owner = 0; owner < state.sessions.size(); ++owner) {
            auto& service = state.sessions[owner].service;
            decltype(service.sites) sites;
            auto result = scenes.each<Components::TraceSite>(runtime, [&](unsigned i, Object& obj, const auto& site) -> Status {
                auto position = view.position(obj) + Point{site.x, site.y};
                if (nearest(scenes, state, i, position, Scope::All) != owner) return {};
                if (!sites.try_push_back({position, site.kind, site.wall, i})) return fail("Too many trace sites");
                return {};
            });
            if (!result) return result;
            service.spirit.removeIf([&](Finding& finding) {
                if (finding.site < 0) return false;
                const auto id = service.sites[finding.site].object;
                for (unsigned i = 0; i < sites.size(); ++i)
                    if (sites[i].object == id) {
                        finding.site = int(i);
                        return false;
                    }
                if (service.inspected == finding.id) service.inspected = 0;
                return true;
            });
            service.sites = std::move(sites);
        }
        return {};
    }

    Status select(Runtime& runtime, Scenes& scenes, const ViewState& view, ServiceState& state,
                  MovementState::Actor* actor, bool locked = false) {
        const auto position = actor ? actor->position() : Point{};
        const auto target = state.target;
        state.participant = actor ? actor->index : ~0u;
        state.target = ~0u;
        state.interaction.range = -1;
        float distance{};
        bool reachable{};
        auto result = targets_.each(scenes, runtime, [&](unsigned index, Object& obj) {
            if (locked && index != target) return;
            auto point = view.position(obj);
            auto session = nearest(scenes, state, index, point);
            if (session == ~0u || (locked && state.current != session)) return;
            auto* obstacle = obj.getComponent<Components::Obstacle>();
            auto shape = obstacle ? Barrier::from(point, *obstacle) : Barrier{point, {}};
            auto range = obj.getComponent<Components::Interactive>()->range;
            auto gap = shape.distance(position);
            bool near = gap <= range;
            if (state.target != ~0u && (near != reachable ? !near : gap >= distance)) return;
            state.current = session;
            state.target = index;
            state.booth = point;
            state.interaction.range = range;
            state.interaction.booth = shape;
            reachable = near;
            distance = gap;
        });
        if (state.target == ~0u) {
            state.booth = {};
            state.interaction = {};
        }
        return result;
    }
};
}
