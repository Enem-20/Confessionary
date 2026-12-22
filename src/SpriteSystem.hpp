#pragma once

#include "ChurchSprites.hpp"
#include "VisionSystem.hpp"

namespace Gameplay {
struct SpriteSystem {
    using Dependencies = Uses<ViewSystem, MovementSystem, ServiceSystem, VisionSystem>;
    ChurchSprites sprites;
    bool ready{};

    Status start(Runtime& runtime, Scenes& scenes, ViewSystem& world, MovementSystem& movement,
                 ServiceSystem&, VisionSystem& vision) {
        using Alpha::Engine::Rectangle;
        ChurchSprites::Loader loader;
        sprites.origin(world.originY);
        auto bind = [&](unsigned index, Object& obj, const Rectangle& shape) -> Status {
            if (obj.getComponent<Components::ChurchSprite>()) {
                if (!ready) {
                    if (auto status = loader.open(); !status) return status;
                    ready = true;
                }
                if (auto status =
                        sprites.bind(runtime, scenes, loader, obj, shape, index, movement.find(index));
                    !status)
                    return status;
            } else if (!obj.getComponent<Components::Group>())
                return {};
            return obj.removeComponent<Rectangle>();
        };
        if (auto result = scenes.each<Rectangle>(runtime, bind); !result) return result;
        if (ready && !sprites.prepare(vision.lights)) return fail("Cannot prepare sprite lighting");
        return {};
    }
    Status update(Runtime&, Scenes&, float, const Commands&, ViewSystem& world, MovementSystem& movement,
                  ServiceSystem& state, VisionSystem& vision) {
        sprites.animate(movement.focus(world.player), state.participant, vision.lights.left());
        return {};
    }
    Status draw(Runtime& runtime, Scenes& scenes, ViewSystem& world, MovementSystem&, ServiceSystem& state,
                VisionSystem& vision) {
        if (!ready) return {};
        auto area = bounds(runtime, scenes);
        if (area.w < 2 || area.h < 2) return {};
        auto* faith = state.faith(runtime, scenes);
        return sprites.draw(runtime, scenes, area, world, vision.lights, state.service(), faith != nullptr,
                            faith ? faith->value : 100, world.time);
    }
};
}
