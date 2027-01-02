#pragma once

namespace Gameplay::Components {
struct Interactor {
    static constexpr char editorGroup[] = "Interaction";
    static const Interactor defaults;
    int mode{};
    float radius{defaults.radius};
};
}
