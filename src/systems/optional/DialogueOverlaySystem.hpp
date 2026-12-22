#pragma once

#include "DialogueSystem.hpp"

namespace Gameplay {
struct DialogueOverlaySystem {
    static constexpr int order = 20;
    using Dependencies = Uses<DialogueSystem>;
    Status draw(Runtime& runtime, Scenes& scenes, DialogueSystem& dialogue) {
        return dialogue.paint(runtime, scenes);
    }
};
}
