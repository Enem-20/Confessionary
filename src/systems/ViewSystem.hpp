#pragma once

#include "components/View2D.hpp"
#include "scene/ViewState.hpp"

namespace Gameplay {
struct ViewSystem {
    static constexpr auto phase = FramePhase::Input;
    using Resource = ViewState;
    Scenes::Selection<Alpha::Engine::ComponentMatch::All, Components::View2D> cameras;
    Status select(Runtime& runtime, Scenes& scenes, ViewState& state);
    Status start(Runtime& runtime, Scenes& scenes, ViewState& state);
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands&, ViewState& state);
};
}
