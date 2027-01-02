#pragma once

namespace Gameplay::Components {
struct SpriteOffset {
    static constexpr char editorGroup[] = "Sprites";
    float dx{}, dy{}, dw{}, dh{}, z{};
};
}
