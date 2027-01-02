#pragma once

namespace Gameplay::Components {
struct DialoguePanel {
    static constexpr char editorGroup[] = "Interaction";
    static const DialoguePanel defaults;
    bool autoStart{defaults.autoStart};
    int player{};
};
}
