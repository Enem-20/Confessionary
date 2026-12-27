#pragma once

#include "scene/Viewport.hpp"
#include "input/Commands.hpp"
#include "ChurchLighting.hpp"
#include "scene/ViewState.hpp"
#include "service/ServiceState.hpp"

namespace Gameplay {
struct VisionState {
    ChurchLighting lights;
    bool tracking{};

    void aim(Region area, const Commands& keys, const ViewState& world, MovementState& movement,
             const ServiceState& state) {
        auto inside = state.service().inside;
        auto* actor = inside ? state.actor(movement) : movement.focus(world.player);
        auto& input = keys.forPlayer(actor ? actor->player : world.player);
        lights.setBooth(state.booth);
        lights.aim(inside ? state.booth : (actor ? actor->position() : Point{}), world.view, area,
                   input.motion.aim, input.dialogue.pointer(), !inside);
    }
};
}
