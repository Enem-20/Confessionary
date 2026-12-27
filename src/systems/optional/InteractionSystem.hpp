#pragma once

#include "components/InteractionText.hpp"
#include "components/Interactive.hpp"
#include "components/Obstacle.hpp"
#include "scene/SceneTypes.hpp"
#include <vector>
#include <Alpha/Engine/Interaction2D.hpp>

namespace Gameplay {
struct MovementState;
struct ViewState;
struct DialogueState;

class InteractionSystem {
    using Interactions = Alpha::Engine::Physics::Interaction2D;
    struct Contact {
        unsigned index;
        Interactions contacts;
        std::string hint;
    };
    std::vector<Contact> contacts_;
    Scenes::Selection<Alpha::Engine::ComponentMatch::All, Components::InteractionText> labels;
    Scenes::Selection<Alpha::Engine::ComponentMatch::All, Components::Interactive, Components::Obstacle> targets;
    std::vector<unsigned> labels_;
    std::vector<unsigned> targets_;
    void interact(Runtime& runtime, Scenes& scenes, Object& player, Point p, bool use, const ViewState& view,
                  Contact& contact);

  public:
    static constexpr auto phase = FramePhase::Rendering;
    static constexpr int order = 30;
    Status update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, const ViewState& view, MovementState& movement);
    Status draw(Runtime& runtime, Scenes& scenes, const ViewState& world, const DialogueState& ui, MovementState& movement);
};
}
