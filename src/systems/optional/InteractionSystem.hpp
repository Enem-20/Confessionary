#pragma once

#include "dialogue/DialogueState.hpp"
#include "movement/MovementState.hpp"
#include <Alpha/Engine/Interaction2D.hpp>

namespace Gameplay {
class InteractionSystem {
    using Interactions = Alpha::Engine::Physics::Interaction2D;
    struct Contact {
        MovementState::Actor* actor;
        Interactions contacts;
        std::string hint;
    };
    std::vector<Contact> contacts_;
    std::vector<unsigned> labels_;
    std::vector<unsigned> targets_;
    void interact(Runtime& runtime, Scenes& scenes, Object& player, bool use, const ViewState& view,
                  Contact& contact);

  public:
    static constexpr auto phase = FramePhase::Rendering;
    static constexpr int order = 30;
    Status start(Runtime& runtime, Scenes& scenes, MovementState& movement);
    Status update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, const ViewState& view);
    Status draw(Runtime& runtime, Scenes& scenes, const ViewState& world, const DialogueState& ui);
};
}
