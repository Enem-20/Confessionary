#pragma once

#include "SpriteSystem.hpp"
#include "ConfessionController.hpp"
#include "ConfessionView.hpp"

namespace Gameplay {
struct ConfessionSystem {
    static constexpr int order = 40;
    using Dependencies = Uses<ViewSystem, MovementSystem, ServiceSystem, VisionSystem, SpriteSystem>;
    ConfessionView hud;

    Status start(Runtime&, Scenes&, ViewSystem&, MovementSystem&, ServiceSystem& state, VisionSystem&,
                 SpriteSystem&) {
        if (state.present() && !hud.load()) return fail("Cannot load confession interface");
        return {};
    }
    Status update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, ViewSystem& world,
                  MovementSystem& movement, ServiceSystem& state, VisionSystem& vision, SpriteSystem&) {
        auto* faith = state.faith(runtime, scenes);
        if (!faith) return {};
        auto area = bounds(runtime, scenes);
        auto& service = state.service();
        auto& interaction = state.interaction;
        auto* actor = state.participant;
        if (!actor) return {};
        const auto& input = keys.forPlayer(actor->player);
        auto inspected = service.inspected;
        interaction.update(service, actor->position(), world.view, area, input.dialogue.pointer(),
                           [&](Point point) { return vision.lights.visible(point); });
        if (inspected != service.inspected) return {};
        auto inside = service.inside;
        ConfessionController::update(hud.panel, service, *faith, area, input.dialogue, interaction.reachable,
                                     interaction.nearby, interaction.clean);
        if (service.inside != inside) {
            actor->paused = service.inside;
            actor->controller.stop();
            vision.aim(area, keys, world, movement, state);
        }
        return {};
    }
    Status draw(Runtime& runtime, Scenes& scenes, ViewSystem& world, MovementSystem&, ServiceSystem& state,
                VisionSystem&, SpriteSystem& render) {
        auto* faith = state.faith(runtime, scenes);
        if (!faith) return {};
        auto area = bounds(runtime, scenes);
        if (area.w < 2 || area.h < 2) return {};
        hud.panel.layout.resize(area, 1060, 720);
        auto portrait = [&](Region r, unsigned tint) {
            return !render.sprites.hasPlayer() || render.sprites.portrait(r, tint, world.time);
        };
        auto& interaction = state.interaction;
        if (!hud.draw(runtime.draw(), state.service(), faith->value, interaction.reachable,
                      interaction.nearby, interaction.clean, portrait))
            return fail("Confession interface overflow");
        return {};
    }
};
}
