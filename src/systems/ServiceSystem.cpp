#include "ServiceSystem.hpp"
#include "components/Service.hpp"
#include "components/Spirituality.hpp"
#include "input/Commands.hpp"

namespace Gameplay {
Status ServiceSystem::prepare(const Scenes::Pending& pending, Scenes::BodyBudget&) {
    for (unsigned i = 0; i < pending.size(); ++i) {
        auto* obj = pending.object(i);
        if (obj && obj->getComponent<Components::Service>() && !obj->getComponent<Components::Spirituality>())
            return fail("Service requires Spirituality on the same object");
    }
    return {};
}

Status ServiceSystem::sync(Runtime& runtime, Scenes& scenes, const ViewState& view, MovementState& movement, ServiceState& state) {
    return sessions.sync(runtime, scenes, view, state, seed, [&](bool retained) -> Status {
        if (!retained) {
            if (auto* actor = state.actor(movement)) actor->paused = false;
            state.clearInteraction();
        }
        if (!state.configured()) return {};
        return bindings.bindSites(runtime, scenes, view, state);
    });
}

Status ServiceSystem::start(Runtime& runtime, Scenes& scenes, const ViewState& view, MovementState& movement, ServiceState& state) {
    if (auto status = sync(runtime, scenes, view, movement, state); !status) return status;
    return bindings.select(runtime, scenes, view, state, movement.focus(view.player));
}

Status ServiceSystem::update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, const ViewState& view,
    MovementState& movement, ServiceState& state) {
    if (auto status = sync(runtime, scenes, view, movement, state); !status) return status;
    if (!state.configured()) return {};
    sessions.tick(runtime, scenes, view, dt, state);
    auto* participant = state.actor(movement);
    auto& service = state.service();
    if (service.inside || service.inspected) {
        if (state.present() && participant && participant->active) {
            if (auto result = bindings.select(runtime, scenes, view, state, participant, true); !result) return result;
            if (!service.inside || state.target != ~0u) return {};
        }
        if (participant) participant->paused = false;
        service.inside = false;
        service.inspected = 0;
        state.clearInteraction();
    }
    if (!state.present()) {
        state.clearInteraction();
        state.selectEnabled();
        if (!state.present()) return {};
    }
    for (auto& actor : movement.actors) {
        if (!actor.active || actor.player < 0) continue;
        const auto& d = keys.forPlayer(actor.player).dialogue;
        if (d.enter || d.primary || d.inspect || d.click) {
            if (auto result = bindings.select(runtime, scenes, view, state, &actor); !result) return result;
            if (d.inspect || d.click || state.interaction.booth.distance(actor.position()) <= state.interaction.range)
                return {};
        }
    }
    return bindings.select(runtime, scenes, view, state, movement.focus(view.player));
}
}
