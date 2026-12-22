#pragma once

#include "ViewState.hpp"
#include "ServiceState.hpp"
#include <chrono>

namespace Gameplay {
struct ServiceSystem {
    static constexpr auto phase = Phases::Service;
    using Resource = ServiceState;

    Status start(Runtime& runtime, Scenes& scenes, const ViewState& view, MovementState& movement, ServiceState& state) {
        auto bind = [&](unsigned index, Object& obj, const Components::Service& config) -> Status {
            auto* spirit = obj.getComponent<Components::Spirituality>();
            auto seed = unsigned(std::chrono::steady_clock::now().time_since_epoch().count());
            state.sessions.emplace_back();
            auto& session = state.sessions.back();
            if (!spirit || !session.service.start(config, *spirit, seed + index + 37))
                return fail("Service requires Spirituality on the same object");
            session.owner = int(index);
            session.centre = view.position(obj);
            return {};
        };
        if (auto result = scenes.each<Components::Service>(runtime, bind); !result) return result;
        if (state.sessions.empty()) {
            state.sessions.emplace_back();
            return {};
        }
        auto result = scenes.each(runtime, [&](unsigned i, Object& obj) -> Status {
            if (auto* site = obj.getComponent<Components::TraceSite>()) {
                auto position = view.position(obj) + Point{site->x, site->y};
                auto& service = state.sessions[state.nearest(scenes, i, position)].service;
                if (!service.sites.try_push_back({position, site->kind, site->wall}))
                    return fail("Too many trace sites");
            }
            if (auto* target = obj.getComponent<Components::Interactive>()) {
                auto point = view.position(obj);
                auto* obstacle = obj.getComponent<Components::Obstacle>();
                auto shape = obstacle ? Barrier::from(point, *obstacle) : Barrier{point, {}};
                state.booths.push_back({point, shape, target->range, state.nearest(scenes, i, point)});
            }
            return {};
        });
        state.select(movement.focus(view.player));
        return result;
    }
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, const ViewState& view,
                  MovementState& movement, ServiceState& state) {
        if (!state.present()) return {};
        for (auto& session : state.sessions) {
            auto* obj = scenes.object(runtime, session.owner);
            if (!obj || !obj->active()) continue;
            auto* spirit = obj->getComponent<Components::Spirituality>();
            if (!spirit) return fail("Missing Spirituality component");
            session.service.tick(dt, spirit->value);
        }
        if (state.participant && !state.participant->active) {
            state.participant->paused = false;
            state.service().inside = false;
            state.service().inspected = 0;
        }
        if (state.service().inside || state.service().inspected) return {};
        auto* focus = movement.focus(view.player);
        for (auto& actor : movement.actors) {
            if (!actor.active || actor.player < 0) continue;
            const auto& d = keys.forPlayer(actor.player).dialogue;
            if (d.enter || d.primary || d.inspect || d.click) {
                state.select(&actor);
                if (d.inspect || d.click || state.interaction.booth.distance(actor.position()) <= state.interaction.range)
                    return {};
            }
        }
        state.select(focus);
        return {};
    }
};
}
