#pragma once

#include "DialogueState.hpp"

namespace Gameplay {
struct DialogueSystem {
    static constexpr auto phase = Phases::Dialogue;
    using Resource = DialogueState;

    Status start(Runtime& runtime, Scenes& scenes, const ViewState& view, DialogueState& ui) {
        bool labels{};
        auto bind = [&](unsigned, Object& obj) -> Status {
            if (obj.getComponent<Components::ViewportPanel>()) ui.viewport = true;
            if (obj.getComponent<Components::InteractionText>()) labels = true;
            if (auto* settings = obj.getComponent<Components::DialoguePanel>()) {
                auto& c = ui.conversations.emplace_back();
                if (!DialogueAssets::load(c.dialogue) || !c.panel.load(DialogueAssets::layout))
                    return fail("Invalid conversation");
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
            ui.background = Canvas::layerBase(view.background, ui.layout["InteractionViewport"]);
        } else if (!ui.conversations.empty()) {
            auto& panel = ui.conversations.front().panel;
            ui.background = Canvas::layerBase(view.background, panel.layout[panel.roles.panel]);
        }
        return {};
    }
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, DialogueState& ui) {
        for (auto& c : ui.conversations) {
            const auto& input = keys.forPlayer(c.player).dialogue;
            c.panel.update(c.dialogue, input, input.use, bounds(runtime, scenes), dt);
        }
        return {};
    }
};
}
