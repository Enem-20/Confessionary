#pragma once

#include "scene/ViewState.hpp"

namespace Gameplay {
struct ViewSystem {
    static constexpr auto phase = FramePhase::Input;
    using Resource = ViewState;
    Status start(Runtime& runtime, Scenes& scenes, ViewState& state);
    Status update(Runtime& runtime, Scenes& scenes, float dt, const Commands&, ViewState& state);
};
}
