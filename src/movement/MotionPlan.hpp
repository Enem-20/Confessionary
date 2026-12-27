#pragma once

namespace Gameplay {
enum class MotionPlan { Level, FixedStep, Sync };

constexpr MotionPlan motionPlan(bool camera, bool actors, bool moving, bool paths, bool bodies) {
    if (!camera && !actors && !paths) return MotionPlan::Level;
    return moving || paths || bodies ? MotionPlan::FixedStep : MotionPlan::Sync;
}
}
