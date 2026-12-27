#pragma once

#include "components/Service.hpp"
#include "components/Spirituality.hpp"
#include "ChurchInteraction.hpp"
#include "movement/MovementState.hpp"

namespace Gameplay {
struct ServiceState {
    struct Session {
        Service service;
        int owner{-1};
        Point centre{};
        bool enabled{};
    };
    Scenes::Storage::List<Session, "Service"> sessions;
    ChurchInteraction interaction;
    Point booth{};
    unsigned current{};
    unsigned participant{~0u}, target{~0u};

    MovementState::Actor* actor(MovementState& movement) const { return movement.find(participant); }
    Service& service() { return sessions[current].service; }
    const Service& service() const { return sessions[current].service; }
    bool configured() const { return !sessions.empty() && sessions.front().owner >= 0; }
    bool present() const { return !sessions.empty() && sessions[current].enabled; }
    void selectEnabled() {
        if (present()) return;
        for (unsigned i = 0; i < sessions.size(); ++i)
            if (sessions[i].enabled) { current = i; return; }
    }
    void clearInteraction() {
        participant = target = ~0u;
        interaction = {};
        booth = {};
    }
    Components::Spirituality* faith(Runtime& runtime, const Scenes& scenes) const {
        auto* obj = present() ? scenes.object(runtime, sessions[current].owner) : nullptr;
        if (!obj || !obj->active() || !obj->getComponent<Components::Service>()) return nullptr;
        return obj->getComponent<Components::Spirituality>();
    }
};
}
