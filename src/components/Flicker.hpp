#pragma once

namespace Gameplay::Components {
struct Flicker {
    static constexpr char editorGroup[] = "Lighting";
    static const Flicker defaults;
    float radiusDelta{defaults.radiusDelta}, intensityDelta{defaults.intensityDelta}, rate{defaults.rate}, secondary{defaults.secondary};
};
}
