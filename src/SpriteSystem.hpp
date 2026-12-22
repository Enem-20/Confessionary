#pragma once

#include "SpriteState.hpp"
#include "VisionState.hpp"

namespace Gameplay {
struct SpriteSystem {
    static constexpr auto phase = Phases::Sprites;
    using Resource = SpriteState;

    Status start(Runtime& runtime, Scenes& scenes, const ViewState& world, MovementState& movement,
                 VisionState& vision, SpriteState& render) {
        using Alpha::Engine::Rectangle;
        ChurchSprites::Loader loader;
        render.sprites.origin(world.originY);
        auto bind = [&](unsigned index, Object& obj, const Rectangle& shape) -> Status {
            if (obj.getComponent<Components::ChurchSprite>()) {
                if (!render.ready) {
                    if (auto status = loader.open(); !status) return status;
                    render.ready = true;
                }
                if (auto status =
                        render.sprites.bind(runtime, scenes, loader, obj, shape, index, movement.find(index));
                    !status)
                    return status;
            } else if (!obj.getComponent<Components::Group>())
                return {};
            return obj.removeComponent<Rectangle>();
        };
        if (auto result = scenes.each<Rectangle>(runtime, bind); !result) return result;
        if (render.ready && !render.sprites.prepare(vision.lights)) return fail("Cannot prepare sprite lighting");
        return {};
    }
    Status update(Runtime&, Scenes&, float, const Commands&, const ViewState& world, MovementState& movement,
                  const ServiceState& state, const VisionState& vision, SpriteState& render) {
        render.sprites.animate(movement.focus(world.player), state.participant, vision.lights.left());
        return {};
    }
    Status draw(Runtime& runtime, Scenes& scenes, const ViewState& world, const ServiceState& state,
                VisionState& vision, SpriteState& render) {
        if (!render.ready) return {};
        auto area = bounds(runtime, scenes);
        if (area.w < 2 || area.h < 2) return {};
        auto* faith = state.faith(runtime, scenes);
        return render.sprites.draw(runtime, scenes, area, world, vision.lights, state.service(), faith != nullptr,
                            faith ? faith->value : 100, world.time);
    }
};
}
