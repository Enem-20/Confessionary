#pragma once

namespace Gameplay::Components {
struct Interactive {
    static constexpr char editorGroup[] = "Interaction";
    static const Interactive defaults;
    float range{defaults.range};
};
}
