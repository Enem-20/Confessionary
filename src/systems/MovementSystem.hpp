#pragma once

#include "movement/MovementState.hpp"
#include "movement/Obstacles.hpp"

namespace Gameplay {
namespace Components { struct Movement; }
struct ViewState;

struct MovementSystem {
    static constexpr auto phase = Phases::Bodies;
    using Resource = MovementState;
    Obstacles obstacles;
    static Status validateActor(const Object& obj);
    static Status prepare(const Scenes::Pending& pending, Scenes::BodyBudget& budget);
    Status attach(MovementState& state, Scenes& scenes, unsigned i, Object& obj, Point origin);
    Status start(Runtime& runtime, Scenes& scenes, const ViewState& view, MovementState& state);
    Scenes::Selection<Alpha::Engine::ComponentMatch::All, Components::Movement> movers;
    Status update(Runtime&, Scenes&, float, const Commands&, const ViewState&, MovementState&);
};
}
