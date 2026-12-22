#pragma once

#include "VisionState.hpp"

namespace Gameplay {
struct VisionSystem {
    static constexpr auto phase = Phases::Vision;
    using Resource = VisionState;

    Status start(Runtime& runtime, Scenes& scenes, const ViewState& world, MovementState& movement,
                 const ServiceState& service, VisionState& vision) {
        vision.lights.setBooth(service.booth);
        auto* focus = movement.focus(world.player);
        return scenes.each(runtime, [&](unsigned i, Object& obj) -> Status {
            if (auto* eye = obj.getComponent<Components::Vision>();
                eye && (!vision.tracking || (focus && i == focus->index))) {
                vision.tracking = true;
                vision.lights.vision = *eye;
            }
            if (!vision.lights.bind(obj, world.position(obj))) return fail("Too many lights or obstacles");
            return {};
        });
    }
    Status update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, const ViewState& world,
                  MovementState& movement, const ServiceState& state, VisionState& vision) {
        if (vision.tracking || state.present()) vision.aim(bounds(runtime, scenes), keys, world, movement, state);
        return {};
    }
};
}
