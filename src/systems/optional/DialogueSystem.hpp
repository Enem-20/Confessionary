#pragma once

#include "dialogue/DialogueState.hpp"

namespace Gameplay {
struct DialogueSystem {
    static constexpr auto phase = Phases::Dialogue;
    using Resource = DialogueState;
    Status start(Runtime& runtime, Scenes& scenes, const ViewState& view, DialogueState& ui);
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, DialogueState& ui);
};
}
