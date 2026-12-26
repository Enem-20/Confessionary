#pragma once

#include <Scenes.hpp>
#include "components/Church.hpp"
#include "components/Prototype.hpp"
#include <Alpha/Engine/Controller2D.hpp>
#include <Alpha/Engine/CameraProjection2D.hpp>
#include "Commands.hpp"
#include <Alpha/Engine/Display2D.hpp>
#if ALPHA_GAME_OPTIONAL_SCENES
#include <Alpha/Engine/DialogueView.hpp>
#include <GameDialogue.hpp>
#endif

namespace Gameplay {
struct Input {
    Commands frame;
    Scenes::Selection<Alpha::Engine::ComponentMatch::Any, Components::PlayerInput, Components::DialoguePanel> bindings;
    const Commands& read(Alpha::Engine::Runtime& runtime, Scenes& scenes) {
        frame.players.sample(runtime, [&](auto enable) {
            (void)bindings.each(scenes, runtime, [&](unsigned, Alpha::Engine::GameObject& obj) -> Alpha::Engine::Status {
                if (auto* binding = obj.getComponent<Components::PlayerInput>()) enable(binding->player);
                if (auto* panel = obj.getComponent<Components::DialoguePanel>()) enable(panel->player);
                return {};
            });
        });
        frame.scene = frame.forPlayer(0).scene;
        return frame;
    }
};

using Point = Alpha::Engine::Point2D;
using Region = Alpha::Engine::UI::WidgetArea;
#if ALPHA_GAME_OPTIONAL_SCENES
using Canvas = Alpha::Engine::UI::WidgetCanvas;
#endif
using Physics = Alpha::Engine::Physics::Controller2D;
using Barrier = Alpha::Engine::Physics::Barrier2D;

inline Region bounds(Alpha::Engine::Runtime& runtime, const Scenes& scenes) {
    return Alpha::Engine::UI::viewport(runtime, scenes);
}
}
