#pragma once

#include "service/Service.hpp"
#include <Alpha/Engine/FixedVisibility2D.hpp>

inline bool portableContracts() {
    using namespace Alpha::Engine;
    GameList<int, 2> values;
    if (!values.try_push_back(4) || !values.try_push_back(8) || values.try_push_back(12)) return false;
    if (values.resize(3) || values.size() != 2 || values[1] != 8 || !values.valid()) return false;
    Gameplay::Spirit spirit;
    for (unsigned i = 1; i <= spirit.effects.max_size(); ++i)
        if (spirit.add({}) != i || !spirit.find(i)) return false;
    auto last = spirit.serial;
    if (spirit.add({}) || spirit.serial != last || !spirit.effects.valid() || spirit.find(last + 1))
        return false;
    spirit.removeIf([](const auto& item) { return item.id == 1; });
    if (spirit.add({}) != last + 1 || !spirit.find(last + 1)) return false;
    FixedVisibility2D<1> sight;
    if (!sight.add({.463348f, 1.681427f}, {.3395075f, .897766f}) || sight.add({}, {})) return false;
    sight.move({.12f, .79f});
    if (!sight.sees({.4f, 2.45f}, {1, 0}, .61f, 10, 2)) return false;
    sight.move({.45f, .75f});
    return !sight.sees({.4f, 2.7f}, {1, 0}, .61f, 10, 2);
}
