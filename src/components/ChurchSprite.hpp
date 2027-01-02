#pragma once

namespace Gameplay::Components {
struct ChurchSprite {
    static constexpr char editorGroup[] = "Church";
    int order{};
    float dx{}, dy{}, dw{}, dh{};
    bool visionSurface{};
};
}
