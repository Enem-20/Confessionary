#include "LightingStyle.hpp"

namespace Gameplay::Components {
constinit const LightingStyle LightingStyle::defaults{
    .ambient = {
        .red = .32f,
        .green = .46f,
        .blue = .85f,
        .intensity = .12f,
        .faithGain = .16f
    },
    .lantern = {
        .red = 1,
        .green = .65f,
        .blue = .32f,
        .intensity = .88f,
        .radius = 4.1f,
        .innerRadius = .6f,
        .y = .45f
    },
    .shadows = {
        .lightOpacity = .95f,
        .lightEmitterRadius = .14f,
        .lanternOpacity = .95f,
        .lanternEmitterRadius = .18f,
        .windowSpread = .07f
    },
    .candleRadius = 4.8f,
    .candle = {
        .red = 255,
        .green = 128,
        .blue = 46,
        .intensity = .76f,
        .faithGain = .95f,
        .glow = 1
    },
    .dust = {
        .count = 7,
        .speed = .014f,
        .variation = .018f,
        .drift = .51f,
        .shimmer = 1.4f,
        .size = .075f,
        .spread = .065f,
        .brightness = 230.f
    },
    .useShader = true
};
}
