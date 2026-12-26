#pragma once

#include "movement/MovementState.hpp"
#include "movement/Obstacles.hpp"
#include <LevelControls.hpp>

namespace Gameplay {
struct ViewState;
struct PathState;

struct MovementSystem {
    static constexpr auto phase = FramePhase::Physics;
    using Resource = MovementState;
    [[no_unique_address]] LevelControls levelControls;
    Obstacles obstacles;
    static Status validateActor(const Object& obj);
    static Status prepare(const Scenes::Pending& pending, Scenes::BodyBudget& budget);
    Status attach(MovementState& state, Scenes& scenes, unsigned i, Object& obj, Point origin);
    Status start(Runtime& runtime, Scenes& scenes, const ViewState& view, MovementState& state);
    Scenes::Selection<Alpha::Engine::ComponentMatch::All, Components::Movement> movers;
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands& keys, const ViewState& view,
#if ALPHA_GAME_OPTIONAL_SCENES
                  PathState& paths,
#endif
                  MovementState& state);
};
}
