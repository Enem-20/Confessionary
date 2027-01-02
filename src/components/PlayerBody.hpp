#pragma once

namespace Gameplay::Components {
struct PlayerBody {
    static constexpr char editorGroup[] = "Player & Motion";
    static const PlayerBody defaults;
    float width{defaults.width}, height{defaults.height}, offsetX{}, offsetY{}, radius{};
};
}
