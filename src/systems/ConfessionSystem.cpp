#include "ConfessionSystem.hpp"
#include "scene/Viewport.hpp"
#include "input/Commands.hpp"
#include "rendering/SpriteState.hpp"
#include "rendering/VisionState.hpp"
#include "confession/ConfessionController.hpp"

namespace Gameplay {
Status ConfessionSystem::start(Runtime& runtime, Scenes&, const ServiceState& state) {
    if (state.configured() && !ready && !(ready = hud.load() && hud.panel.mount(runtime.ui()))) return fail("Cannot load confession interface");
    return {};
}

Status ConfessionSystem::update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, const ViewState& world,
    MovementState& movement, ServiceState& state, VisionState& vision) {
    if (!ready && state.configured())
        if (auto status = start(runtime, scenes, state); !status) return status;
    auto* faith = state.faith(runtime, scenes);
    if (!faith) return {};
    auto area = bounds(runtime, scenes);
    auto& service = state.service();
    auto& interaction = state.interaction;
    auto* actor = state.actor(movement);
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

Status ConfessionSystem::draw(Runtime& runtime, Scenes& scenes, const ViewState& world, ServiceState& state, SpriteState& render) {
    if (!state.present()) return {};
    auto area = bounds(runtime, scenes);
    if (area.w < 2 || area.h < 2) return {};
    auto* faith = state.faith(runtime, scenes);
    if (!faith) return {};
    hud.panel.layout.resize(area, 1060, 720);
    auto portrait = [&](Region r, unsigned tint) {
        return render.sprites.portrait(runtime, scenes, r, tint, world.time);
    };
    auto& interaction = state.interaction;
    if (!hud.draw(runtime.draw(), state.service(), faith->value, interaction.reachable,
                  interaction.nearby, interaction.clean, portrait))
        return fail("Confession interface overflow");
    return {};
}
}
