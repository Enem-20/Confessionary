#pragma once

#include "service/ServiceState.hpp"

namespace Gameplay {
struct ViewState;

struct ServiceSystem {
    static constexpr auto phase = Phases::Service;
    using Resource = ServiceState;
    Status start(Runtime& runtime, Scenes& scenes, const ViewState& view, MovementState& movement, ServiceState& state);
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, const ViewState& view,
                  MovementState& movement, ServiceState& state);
};
}
