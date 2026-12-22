#pragma once

#include "ChurchLighting.hpp"
#include "MovementSystem.hpp"
#include "ServiceSystem.hpp"

namespace Gameplay {
struct VisionSystem {
    using Dependencies = Uses<ViewSystem, MovementSystem, ServiceSystem>;
    ChurchLighting lights;
    bool tracking{};

    Status start(Runtime& runtime, Scenes& scenes, ViewSystem& world, MovementSystem& movement,
                 ServiceSystem& service) {
        lights.setBooth(service.booth);
        auto* focus = movement.focus(world.player);
        return scenes.each(runtime, [&](unsigned i, Object& obj) -> Status {
            if (auto* eye = obj.getComponent<Components::Vision>();
                eye && (!tracking || (focus && i == focus->index))) {
                tracking = true;
                lights.vision = *eye;
            }
            if (!lights.bind(obj, world.position(obj))) return fail("Too many lights or obstacles");
            return {};
        });
    }
    Status update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, ViewSystem& world,
                  MovementSystem& movement, ServiceSystem& state) {
        if (tracking || state.present()) aim(bounds(runtime, scenes), keys, world, movement, state);
        return {};
    }
    void aim(Region area, const Commands& keys, const ViewSystem& world, MovementSystem& movement,
             ServiceSystem& state) {
        auto inside = state.service().inside;
        auto* actor = inside ? state.participant : movement.focus(world.player);
        auto& input = keys.forPlayer(actor ? actor->player : world.player);
        lights.setBooth(state.booth);
        lights.aim(inside ? state.booth : (actor ? actor->position() : Point{}), world.view, area,
                   input.motion.aim, input.dialogue.pointer(), !inside);
    }
};
}
