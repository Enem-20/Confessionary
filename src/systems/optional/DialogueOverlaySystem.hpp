#pragma once

#include "scene/SceneTypes.hpp"

namespace Gameplay {
struct DialogueState;

struct DialogueOverlaySystem {
    static constexpr auto phase = FramePhase::Rendering;

    static constexpr int order = 20;
    Status draw(Runtime& runtime, Scenes& scenes, DialogueState& ui);
};
}
