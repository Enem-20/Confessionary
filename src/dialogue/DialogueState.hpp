#pragma once

#include "scene/ViewState.hpp"
#include <deque>

namespace Gameplay {
struct DialogueState {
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
};
}
