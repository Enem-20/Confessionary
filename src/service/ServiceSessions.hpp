#pragma once

#include "components/Service.hpp"
#include "components/Spirituality.hpp"
#include "components/TraceSite.hpp"
#include "ServiceState.hpp"
#include "scene/ComponentWatch.hpp"

namespace Gameplay {
class ServiceSessions {
    ComponentWatch<Components::TraceSite, "TraceSite"> sites;
    ComponentWatch<Components::Service, "Service"> owners;
    float originY{};
    unsigned hierarchy{};
    unsigned long long membership{~0ull};

public:
    Status sync(Runtime& runtime, Scenes& scenes, const ViewState& view, ServiceState& state,
                auto&& seed, auto&& rebind) {
        const auto revision = runtime.membershipRevision();
        if (!revision) return fail(revision.error());
        if (membership == *revision && hierarchy == scenes.hierarchyRevision() && originY == view.originY &&
            !sites.changed() && !owners.changed()) return {};
        membership = ~0ull;
        sites.clear();
        owners.clear();
        auto& sessions = state.sessions;
        unsigned count = 0;
        for (unsigned i = 0; i < scenes.objectCount(); ++i) {
            auto* obj = scenes.object(runtime, i);
            if (!obj) continue;
            if (!sites.capture(*obj) || !owners.capture(*obj)) return fail("Service binding storage exhausted");
            if (obj->getComponent<Components::Service>() && obj->getComponent<Components::Spirituality>()) ++count;
        }
        if (count > sessions.max_size()) return fail("Service storage exhausted");
        const int selected = state.configured() ? sessions[state.current].owner : -1;
        unsigned keep = 0;
        bool retained = false;
        for (unsigned i = 0; i < sessions.size(); ++i) {
            auto& session = sessions[i];
            auto* obj = session.owner < 0 ? nullptr : scenes.object(runtime, session.owner);
            if (!obj || !obj->getComponent<Components::Service>() || !obj->getComponent<Components::Spirituality>()) continue;
            if (session.owner == selected) {
                state.current = keep;
                retained = true;
            }
            session.service.configure(*obj->getComponent<Components::Service>());
            session.centre = view.position(*obj);
            session.enabled = obj->active();
            if (keep != i) sessions[keep] = std::move(session);
            ++keep;
        }
        if (!retained) state.current = 0;
        if (keep != sessions.size()) sessions.resize(keep);
        if (count > keep) for (unsigned index = 0; index < scenes.objectCount(); ++index) {
            auto* obj = scenes.object(runtime, index);
            auto* config = obj ? obj->getComponent<Components::Service>() : nullptr;
            auto* spirit = config ? obj->getComponent<Components::Spirituality>() : nullptr;
            if (!spirit) continue;
            bool known = false;
            for (const auto& session : sessions) known |= session.owner == int(index);
            if (known) continue;
            sessions.emplace_back();
            auto& session = sessions.back();
            if (!session.service.start(*config, *spirit, seed(index))) return fail("Cannot initialize service");
            session.owner = int(index);
            session.centre = view.position(*obj);
            session.enabled = obj->active();
        }
        if (sessions.empty()) sessions.emplace_back();
        if (!retained) state.selectEnabled();
        if (auto result = rebind(retained); !result) return result;
        originY = view.originY;
        hierarchy = scenes.hierarchyRevision();
        membership = *revision;
        return {};
    }

    static void tick(Runtime& runtime, Scenes& scenes, const ViewState& view, float dt, ServiceState& state) {
        for (auto& session : state.sessions) {
            auto* obj = scenes.object(runtime, session.owner);
            auto* spirit = obj && obj->active() && obj->getComponent<Components::Service>()
                ? obj->getComponent<Components::Spirituality>() : nullptr;
            session.enabled = spirit != nullptr;
            if (!spirit) continue;
            session.centre = view.position(*obj);
            session.service.tick(dt, spirit->value);
        }
    }
};
}
