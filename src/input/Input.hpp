#pragma once

#include "components/DialoguePanel.hpp"
#include "components/PlayerInput.hpp"
#include "Commands.hpp"
#include <Scenes.hpp>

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
}
