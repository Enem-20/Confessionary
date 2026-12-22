#pragma once

#include "DialogueState.hpp"

namespace Gameplay {
struct DialogueOverlaySystem {
    static constexpr auto phase = FramePhase::Rendering;

    static constexpr int order = 20;
    Status draw(Runtime& runtime, Scenes& scenes, DialogueState& ui) {
        if (!ui.viewport && ui.conversations.empty()) return {};
        auto area = bounds(runtime, scenes);
        if (area.w < 2 || area.h < 2) return {};
        Canvas canvas(runtime.draw(), area, ui.font);
        if (ui.viewport) {
            const auto& style = ui.layout["InteractionViewport"];
            float scale = ui.layout.scale();
            canvas.background(style.resolve(area, scale), style, scale);
        }
        for (auto& c : ui.conversations)
            c.panel.draw(canvas, c.dialogue);
        if (!canvas.ok) return fail("Dialogue frame overflow");
        return {};
    }
};
}
