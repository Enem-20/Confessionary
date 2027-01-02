#pragma once

namespace Gameplay::Components {
struct CameraFollower {
    static constexpr char editorGroup[] = "View & Vision";
    static const CameraFollower defaults;
    enum class Mode : int { Instant = 0, Smooth = 1, DeadZone = 2 };

    int mode{defaults.mode};
    float deadZone{defaults.deadZone};
    float smoothSpeed{defaults.smoothSpeed}, deadZoneSpeed{defaults.deadZoneSpeed};

    constexpr Mode followMode() const noexcept { return static_cast<Mode>(mode); }

    static constexpr void editorChoices(auto&& choice) {
        choice("mode", static_cast<int>(Mode::Instant), "Instant");
        choice("mode", static_cast<int>(Mode::Smooth), "Smooth");
        choice("mode", static_cast<int>(Mode::DeadZone), "Dead Zone");
    }
};
}
