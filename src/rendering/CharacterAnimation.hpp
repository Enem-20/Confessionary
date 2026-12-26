#pragma once

#include "movement/MovementState.hpp"
#include <cmath>

namespace Gameplay {
struct CharacterAnimation {
    unsigned selected{};

    void update(auto& characters, MovementState& movement, const MovementState::Actor* focus, const MovementState::Actor* portrait, bool left) {
        selected = ~0u;
        for (auto& sprite : characters) {
            auto* current = movement.find(sprite.index);
            if (!current || !current->active) continue;
            auto& actor = *current;
            if (selected == ~0u || current == portrait) selected = unsigned(&sprite - characters.data());
            auto delta = actor.displacement;
            if (&actor == focus)
                sprite.left = left;
            else if (std::abs(delta.x) > .0001f)
                sprite.left = delta.x < 0;
            if (actor.paused)
                sprite.stride = 0;
            else if (!actor.walking())
                sprite.stride = 2;
            else {
                float step = delta.length() * 5 * (sprite.left == (delta.x < 0) ? 1.f : -1.f);
                sprite.stride = std::fmod(8.f + sprite.stride + step, 8.f);
            }
        }
    }
};
}
