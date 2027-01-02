#pragma once

namespace Gameplay::Components {
struct Service {
    static constexpr char editorGroup[] = "Church";
    static const Service defaults;
    int visitors{defaults.visitors}, minimum{defaults.minimum}, maximum{defaults.maximum};
    float reward{defaults.reward}, penalty{defaults.penalty};
    int streak{defaults.streak};
    float chance{defaults.chance}, reach{defaults.reach}, brightness{defaults.brightness};
};
}
