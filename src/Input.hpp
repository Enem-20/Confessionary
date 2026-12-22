#pragma once

#include <Scenes.hpp>
#include "components/Church.hpp"
#include "components/Prototype.hpp"
#include <Alpha/Engine/Controller2D.hpp>
#include <Alpha/Engine/CameraFollow2D.hpp>
#include "Commands.hpp"
#include <Alpha/Engine/Display2D.hpp>
#if ALPHA_GAME_OPTIONAL_SCENES
#include <Alpha/Engine/DialogueView.hpp>
#include <GameDialogue.hpp>
#endif

namespace Gameplay {
struct Input {
    Commands frame;
    const Commands& read(Alpha::Engine::Runtime& runtime, Scenes& scenes) {
#if ALPHA_PS1
        unsigned port = 0;
        for (auto& slot : frame.ports)
            slot.commands = slot.device.template read<PlayerCommands>(runtime, port++);
#else
        auto& ports = frame.ports;
        for (auto& [_, slot] : ports)
            slot.active = false;
        (void)scenes.each(runtime, [&](unsigned, Alpha::Engine::GameObject& obj) -> Alpha::Engine::Status {
            if (auto* binding = obj.getComponent<Components::PlayerInput>(); binding && binding->player > 0)
                ports[binding->player].active = true;
            if (auto* panel = obj.getComponent<Components::DialoguePanel>(); panel && panel->player > 0)
                ports[panel->player].active = true;
            return {};
        });
        auto second = ports.find(1);
        bool split = second != ports.end() && second->second.active;
        auto window = runtime.windows().main();
        PlayerCommands main;
        if (window) main.keyboard(*window, 0, split);
        frame.primary.commands = frame.primary.device.read(runtime, 0, main);
        frame.scene = frame.primary.commands.scene;
        for (auto it = ports.begin(); it != ports.end();) {
            auto& [id, slot] = *it;
            if (!slot.active) {
                it = ports.erase(it);
                continue;
            }
            PlayerCommands input;
            if (id == 1 && window) input.keyboard(*window, id, split);
            slot.commands = slot.device.read(runtime, unsigned(id), input);
            ++it;
        }
#endif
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
