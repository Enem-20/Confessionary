#pragma once

namespace Gameplay::Components {
struct Inactive {
    static const Inactive defaults;
    bool value{defaults.value};
};
}
