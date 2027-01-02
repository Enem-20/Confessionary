#pragma once

namespace Gameplay::Components {
struct SceneExit {
    static constexpr char editorGroup[] = "Scene";
    static const SceneExit defaults;
    bool enabled{defaults.enabled};
};
}
