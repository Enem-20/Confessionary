#pragma once

namespace Gameplay::Components {
struct Vision {
    static constexpr char editorGroup[] = "View & Vision";
    static const Vision defaults;
    float angle{defaults.angle}, radius{defaults.radius}, near{defaults.near}, peripheral{defaults.peripheral}, eye{defaults.eye};
    float occlusionOpacity{}, occlusionSoftness{defaults.occlusionSoftness};
};
}
