#include "DialogueSystem.hpp"
#include "components/DialoguePanel.hpp"
#include "components/InteractionText.hpp"
#include "components/ViewportPanel.hpp"
#include "scene/Viewport.hpp"
#include "input/Commands.hpp"
#include "dialogue/DialogueState.hpp"
#include <GameDialogue.hpp>

namespace Gameplay {
Status DialogueSystem::start(Runtime& runtime, Scenes& scenes, const ViewState& view, DialogueState& ui) {
    bool labels{};
    auto bind = [&](unsigned, Object& obj) -> Status {
        if (obj.getComponent<Components::ViewportPanel>()) ui.viewport = true;
        if (obj.getComponent<Components::InteractionText>()) labels = true;
        if (auto* settings = obj.getComponent<Components::DialoguePanel>()) {
            auto& c = ui.conversations.emplace_back();
            if (!DialogueAssets::load(c.dialogue) || !c.panel.load(DialogueAssets::layout))
                return fail("Invalid conversation");
            auto name = ui.conversations.size() == 1 ? std::string("Dialogue")
                                                     : "Dialogue" + std::to_string(ui.conversations.size());
            if (!c.panel.mount(runtime.ui(), name, c.dialogue)) return fail("Cannot mount " + name);
            c.player = settings->player;
            if (settings->autoStart) c.dialogue.start();
        }
        return {};
    };
    if (auto result = scenes.each(runtime, bind); !result) return result;
    if (!ui.viewport && ui.conversations.empty() && !labels) return {};
    auto face = DialogueAssets::font();
    if (!face) return fail(face.error());
    ui.font = std::move(*face);
    if (ui.viewport) {
        if (!ui.layout.load(DialogueAssets::layout) || !ui.layout.contains("InteractionViewport"))
            return fail("Invalid interaction viewport");
        auto& style = ui.layout["InteractionViewport"];
        if (!ui.interaction.mount(runtime.ui(), "Interaction", [&](auto& widgets) {
                return widgets.add("InteractionViewport", Alpha::Engine::UI::Group{.background=style.color});
            })) return fail("Cannot mount interaction viewport");
        ui.background = Canvas::layerBase(view.background, style);
    } else if (!ui.conversations.empty()) {
        auto& panel = ui.conversations.front().panel;
        ui.background = Canvas::layerBase(view.background, panel.layout[panel.roles.panel]);
    }
    return {};
}

Status DialogueSystem::update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, DialogueState& ui) {
    for (auto& c : ui.conversations) {
        const auto& input = keys.forPlayer(c.player).dialogue;
        c.panel.update(c.dialogue, input, input.use, bounds(runtime, scenes), dt);
    }
    return {};
}
}
