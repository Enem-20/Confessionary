#pragma once

namespace Gameplay::Components {
struct Health {
    static constexpr char editorGroup[] = "Player & Motion";
    static const Health defaults;
    int hp{defaults.hp};
};
}
