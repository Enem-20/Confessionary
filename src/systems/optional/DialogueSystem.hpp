#pragma once

#include "ViewSystem.hpp"
#include <deque>

namespace Gameplay {
struct DialogueSystem {
    static constexpr int order = 10;
    using Dependencies = Uses<ViewSystem>;
    struct Conversation {
        Alpha::Engine::UI::DialogueView panel;
        Alpha::Engine::Dialogue dialogue;
        int player{};
    };
    Alpha::Engine::UI::BitmapFont font;
    std::deque<Conversation> conversations;
    Alpha::Engine::UI::WidgetLayout layout;
    bool viewport{};
    unsigned background{};

    bool active() const {
        for (const auto& conversation : conversations)
            if (conversation.dialogue.active()) return true;
        return false;
    }
    Status start(Runtime& runtime, Scenes& scenes, ViewSystem& view) {
        bool labels{};
        auto bind = [&](unsigned, Object& obj) -> Status {
            if (obj.getComponent<Components::ViewportPanel>()) viewport = true;
            if (obj.getComponent<Components::InteractionText>()) labels = true;
            if (auto* settings = obj.getComponent<Components::DialoguePanel>()) {
                auto& c = conversations.emplace_back();
                if (!DialogueAssets::load(c.dialogue) || !c.panel.load(DialogueAssets::layout))
                    return fail("Invalid conversation");
                c.player = settings->player;
                if (settings->autoStart) c.dialogue.start();
            }
            return {};
        };
        if (auto result = scenes.each(runtime, bind); !result) return result;
        if (!viewport && conversations.empty() && !labels) return {};
        auto face = DialogueAssets::font();
        if (!face) return fail(face.error());
        font = std::move(*face);
        if (viewport) {
            if (!layout.load(DialogueAssets::layout) || !layout.contains("InteractionViewport"))
                return fail("Invalid interaction viewport");
            background = Canvas::layerBase(view.background, layout["InteractionViewport"]);
        } else if (!conversations.empty()) {
            auto& panel = conversations.front().panel;
            background = Canvas::layerBase(view.background, panel.layout[panel.roles.panel]);
        }
        return {};
    }
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, ViewSystem&) {
        for (auto& c : conversations) {
            const auto& input = keys.forPlayer(c.player).dialogue;
            c.panel.update(c.dialogue, input, input.use, bounds(runtime, scenes), dt);
        }
        return {};
    }
    Status paint(Runtime& runtime, Scenes& scenes) {
        if (!viewport && conversations.empty()) return {};
        auto area = bounds(runtime, scenes);
        if (area.w < 2 || area.h < 2) return {};
        Canvas canvas(runtime.draw(), area, font);
        if (viewport) {
            const auto& style = layout["InteractionViewport"];
            float scale = layout.scale();
            canvas.background(style.resolve(area, scale), style, scale);
        }
        for (auto& c : conversations)
            c.panel.draw(canvas, c.dialogue);
        if (!canvas.ok) return fail("Dialogue frame overflow");
        return {};
    }
};
}
