#pragma once

#include "MotionPlan.hpp"
#include <LevelControls.hpp>

namespace Gameplay {
struct MotionFrame {
    LevelInputSystem::Resource level;
    MotionPlan plan{};
};
}
