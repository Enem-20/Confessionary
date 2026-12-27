#include "Candle.hpp"

namespace Gameplay::Components {
constinit const Candle Candle::defaults{
    .brightness = 1,
    .y = 13.5f / 16,
    .enabled = true
};
}
