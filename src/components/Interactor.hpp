#pragma once

namespace Gameplay::Components {
struct Interactor {
    static const Interactor defaults;
    int mode{};
    float radius{defaults.radius};
};
}
