#pragma once

namespace Gameplay::Components {
struct Inactive {
    static constexpr char editorGroup[] = "Scene";
    static const Inactive defaults;
    bool value{defaults.value};
};
}
