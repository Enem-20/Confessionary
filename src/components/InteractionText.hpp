#pragma once

namespace Gameplay::Components {
struct InteractionText {
    static const InteractionText defaults;
    float offset{defaults.offset}, size{defaults.size};
    int player{defaults.player};
};
}
