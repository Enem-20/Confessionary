#pragma once

namespace Gameplay::Components {
struct View2D {
    static constexpr char editorGroup[] = "View & Vision";
    static const View2D defaults;
    float halfHeight{defaults.halfHeight}, r{}, g{}, b{}, cameraZ{defaults.cameraZ}, fov{};
    bool sky{};
    float originY{defaults.originY};
    int player{}, priority{};
};
}
