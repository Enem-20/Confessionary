#pragma once

namespace Gameplay::Components {
struct WindowLight {
    static constexpr char editorGroup[] = "Lighting";
    static const WindowLight defaults;
    float x{}, y{}, spacing{defaults.spacing}, width{defaults.width};
    float slope{defaults.slope}, drop{defaults.drop}, intensity{defaults.intensity};
    float height{defaults.height};
    int openingMask{defaults.openingMask};
    int panes{defaults.panes};
    int red{defaults.red}, green{defaults.green}, blue{defaults.blue};
    float sideIntensity{defaults.sideIntensity}, beamWidth{defaults.beamWidth};
    bool enabled{defaults.enabled};
};
}
