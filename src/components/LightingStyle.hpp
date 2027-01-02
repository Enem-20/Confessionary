#pragma once

namespace Gameplay::Components {
struct LightingStyle {
    static constexpr char editorGroup[] = "Lighting";
    static const LightingStyle defaults;
    struct LightingAmbient {
        float red{defaults.ambient.red}, green{defaults.ambient.green}, blue{defaults.ambient.blue};
        float intensity{defaults.ambient.intensity}, faithGain{defaults.ambient.faithGain};
    };
    struct LightingLantern {
        float red{defaults.lantern.red}, green{defaults.lantern.green}, blue{defaults.lantern.blue};
        float intensity{defaults.lantern.intensity}, radius{defaults.lantern.radius}, innerRadius{defaults.lantern.innerRadius};
        float x{}, y{defaults.lantern.y};
    };
    struct LightingShadows {
        float lightOpacity{defaults.shadows.lightOpacity}, lightEmitterRadius{defaults.shadows.lightEmitterRadius};
        float lanternOpacity{defaults.shadows.lanternOpacity}, lanternEmitterRadius{defaults.shadows.lanternEmitterRadius};
        float windowSpread{defaults.shadows.windowSpread};
    };
    struct LightingCandle {
        int red{defaults.candle.red}, green{defaults.candle.green}, blue{defaults.candle.blue};
        float intensity{defaults.candle.intensity}, faithGain{defaults.candle.faithGain}, glow{defaults.candle.glow};
    };
    struct LightingDust {
        unsigned count{defaults.dust.count};
        float speed{defaults.dust.speed}, variation{defaults.dust.variation}, drift{defaults.dust.drift}, shimmer{defaults.dust.shimmer};
        float size{defaults.dust.size}, spread{defaults.dust.spread}, brightness{defaults.dust.brightness};
    };
    LightingAmbient ambient;
    LightingLantern lantern;
    LightingShadows shadows;
    float candleRadius{defaults.candleRadius};
    LightingCandle candle;
    LightingDust dust;
    bool useShader{defaults.useShader};
    unsigned shaderPreset{};
    int priority{};

    static constexpr void editorChoices(auto&& choice) {
        choice("useShader", 1, "Slang");
        choice("useShader", 0, "CPU");
    }
};
}
