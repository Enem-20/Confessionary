#pragma once

#include "movement/MotionFrame.hpp"
#include "scene/SceneTypes.hpp"

namespace Gameplay {
struct TransitionSystem {
    static constexpr auto phase = between<FramePhase::Physics, Phases::Service>();
    Status update(Runtime& runtime, Scenes& scenes, float, const Commands&, const MotionFrame& frame) {
        if (frame.plan != MotionPlan::Level) return {};
        return LevelTransitionSystem::apply(runtime, scenes, frame.level);
    }
};
}
