#pragma once

#include <Alpha/Engine/PlayerInput2D.hpp>
#include <Alpha/Engine/DialogueInput.hpp>

#if !ALPHA_PS1
#include <map>
#endif

namespace Gameplay {
struct PlayerCommands {
    Alpha::Engine::Controls2D motion;
    Alpha::Engine::UI::DialogueInput dialogue;
    int scene{-1};
    bool interacting{};

    void keyboard(auto& window, int player, bool split) {
        Alpha::Engine::Controls2D keys;
        if (player == 1) {
            keys.keyboard(window, {{80, 80}, {79, 79}, {82, 82}, {81, 81}});
            dialogue.up |= window.isKeyPressed(82);
            dialogue.down |= window.isKeyPressed(81);
            dialogue.confirm |= window.isKeyPressed(40);
            dialogue.primary |= dialogue.confirm;
            dialogue.enter |= window.isKeyPressed(229);
            dialogue.cancel |= window.isKeyPressed(42);
            dialogue.use |= dialogue.confirm || dialogue.enter;
            interacting |= window.isKeyDown(229) || dialogue.enter;
        } else {
            if (split)
                keys.keyboard(window, {{4, 4}, {7, 7}, {26, 26}, {22, 22}});
            else
                keys.keyboard(window);
            auto d = Alpha::Engine::UI::DialogueInput::keyboard(window);
            if (split) {
                d.up = window.isKeyPressed(26);
                d.down = window.isKeyPressed(22);
                d.confirm = d.primary = window.isKeyPressed(44);
                d.cancel = window.isKeyPressed(41);
                d.use = d.enter || d.confirm;
            }
            dialogue = d;
            interacting |= window.isKeyDown(8) || dialogue.enter;
            constexpr int scenes[]{58, 59, 60, 61, 62};
            for (int i = 0; auto code : scenes) {
                if (window.isKeyPressed(code)) scene = i;
                ++i;
            }
        }
        if (keys.direction.dot(keys.direction) >= motion.direction.dot(motion.direction))
            motion.direction = keys.direction;
    }
    void applyPad(Alpha::Engine::GameInput pad, Alpha::Engine::Point2D stick = {},
                  Alpha::Engine::Point2D look = {}) {
        using Alpha::Engine::GameButton;
        motion.applyPad(pad, stick, look);
        interacting |= pad.held(GameButton::Cross) || pad.held(GameButton::Triangle);
        dialogue.applyPad(pad);
    }
};

struct Commands {
    struct Port {
        Alpha::Engine::PlayerInput2D device;
        PlayerCommands commands;
        bool active{};
    };
#if ALPHA_PS1
    Port ports[2]{};
#else
    Port primary;
    std::map<int, Port> ports;
#endif
    int scene{-1};

    const PlayerCommands& forPlayer(int player) const {
        static constexpr PlayerCommands idle{};
#if ALPHA_PS1
        return unsigned(player) < 2 ? ports[player].commands : idle;
#else
        if (player == 0) return primary.commands;
        auto it = ports.find(player);
        return it != ports.end() && it->second.active ? it->second.commands : idle;
#endif
    }
};
}
