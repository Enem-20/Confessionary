#pragma once

#include "service/ServiceSessions.hpp"
#include "service/ServiceBindings.hpp"
#include "service/ServiceSeed.hpp"

namespace Gameplay {
struct ViewState;

struct ServiceSystem {
    static constexpr auto phase = Phases::Service;
    using Resource = ServiceState;
    ServiceBindings bindings;
    ServiceSessions sessions;
    [[no_unique_address]] ServiceSeed seed;
    static Status prepare(const Scenes::Pending& pending, Scenes::BodyBudget&);
    Status start(Runtime& runtime, Scenes& scenes, const ViewState& view, MovementState& movement, ServiceState& state);
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, const ViewState& view,
                  MovementState& movement, ServiceState& state);

  private:
    Status sync(Runtime& runtime, Scenes& scenes, const ViewState& view, MovementState& movement, ServiceState& state);
};
}
