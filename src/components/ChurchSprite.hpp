#pragma once

namespace Gameplay::Components {
struct ChurchSprite {
    int order{};
    float dx{}, dy{}, dw{}, dh{};
    bool visionSurface{};
};
}
