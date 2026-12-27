#pragma once

namespace Gameplay::Components {
struct PlayerBody {
    static const PlayerBody defaults;
    float width{defaults.width}, height{defaults.height}, offsetX{}, offsetY{}, radius{};
};
}
