#pragma once

#include <Scenes.hpp>
#include <Alpha/Engine/Display2D.hpp>

namespace Gameplay {
using Region = Alpha::Engine::UI::WidgetArea;

inline Region bounds(Alpha::Engine::Runtime& runtime, const Scenes& scenes) {
    return Alpha::Engine::UI::viewport(runtime, scenes);
}
}
