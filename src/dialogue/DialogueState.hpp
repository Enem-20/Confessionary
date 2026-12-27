#pragma once

#include "scene/ViewState.hpp"
#include <Alpha/Engine/DialogueView.hpp>
#include <deque>

namespace Gameplay {
using Canvas = Alpha::Engine::UI::WidgetCanvas;
struct DialogueState {
    struct Conversation {
        Alpha::Engine::UI::DialogueView panel;
        Alpha::Engine::Dialogue dialogue;
        int player{};
    };
    Alpha::Engine::UI::BitmapFont font;
    std::deque<Conversation> conversations;
    Alpha::Engine::UI::WidgetLayout layout;
    Alpha::Engine::UI::PanelWidgets interaction;
    bool viewport{};
    unsigned background{};

    bool active() const {
        for (const auto& conversation : conversations)
            if (conversation.dialogue.active()) return true;
        return false;
    }
};
}
