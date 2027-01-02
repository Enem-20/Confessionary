#pragma once

namespace Gameplay::Components {
struct Spirituality {
    static constexpr char editorGroup[] = "Church";
    static const Spirituality defaults;
    float value{defaults.value};
};
}
