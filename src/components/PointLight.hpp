#pragma once

namespace Gameplay::Components {
struct PointLight {
    static constexpr char editorGroup[] = "Lighting";
    static const PointLight defaults;
    float x{}, y{};
    int red{defaults.red}, green{defaults.green}, blue{defaults.blue};
    float intensity{defaults.intensity}, faithGain{}, radius{defaults.radius}, innerRadius{};
    bool enabled{defaults.enabled};
};
}
