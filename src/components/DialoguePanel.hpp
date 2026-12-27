#pragma once

namespace Gameplay::Components {
struct DialoguePanel {
    static const DialoguePanel defaults;
    bool autoStart{defaults.autoStart};
    int player{};
};
}
