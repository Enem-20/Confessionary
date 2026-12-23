#pragma once

namespace Gameplay::Components {
struct Group {};
struct Boundary {};

struct ChurchSprite {
    int order{};
    float dx{}, dy{}, dw{}, dh{};
    bool visionSurface{};
};

struct Obstacle {
    float x{}, y{}, width{1}, height{1};
    bool capsule{};
};

struct SightFogOccluder {
    float x{}, y{}, width{1}, height{1};
    bool enabled{true};
    float opacity{1};
    float falloffDistance{2.5f};
    bool useObstacle{};
};

struct Movement {
    float speed{1}, acceleration{2}, deceleration{3};
};

struct CameraFollower {
    enum class Mode : int { Instant = 0, Smooth = 1, DeadZone = 2 };

    int mode{static_cast<int>(Mode::DeadZone)};
    float deadZone{.5f};
    float smoothSpeed{5}, deadZoneSpeed{1};

    constexpr Mode followMode() const noexcept { return static_cast<Mode>(mode); }

    static constexpr void editorChoices(auto&& choice) {
        choice("mode", static_cast<int>(Mode::Instant), "Instant");
        choice("mode", static_cast<int>(Mode::Smooth), "Smooth");
        choice("mode", static_cast<int>(Mode::DeadZone), "Dead Zone");
    }
};

struct Spirituality {
    float value{65};
};

struct Service {
    int visitors{5}, minimum{1}, maximum{4};
    float reward{6}, penalty{12};
    int streak{3};
    float chance{.65f}, reach{2.2f}, brightness{2.25f};
};
struct WindowLight {
    float x{}, y{}, spacing{5}, width{1.25f};
    float slope{1.2f}, drop{8}, intensity{.75f};
    float height{2.8f};
    int openingMask{1};
    int panes{3};
    int red{186}, green{223}, blue{255};
    float sideIntensity{.82f}, beamWidth{.37f};
    bool enabled{true};
};

struct PointLight {
    float x{}, y{};
    int red{255}, green{255}, blue{255};
    float intensity{1}, faithGain{}, radius{4.5f}, innerRadius{};
    bool enabled{true};
};

struct Vision {
    float angle{105}, radius{10}, near{2}, peripheral{.36f}, eye{.3f};
    float occlusionOpacity{}, occlusionSoftness{.2f};
};
#if !ALPHA_PS1
struct LightingStyle {
#endif
    struct LightingAmbient {
        float red{.32f}, green{.46f}, blue{.85f};
        float intensity{.12f}, faithGain{.16f};
    };
    struct LightingLantern {
        float red{1}, green{.65f}, blue{.32f};
        float intensity{.88f}, radius{4.1f}, innerRadius{.6f};
        float x{}, y{.45f};
    };
    struct LightingShadows {
        float lightOpacity{.95f}, lightEmitterRadius{.14f};
        float lanternOpacity{.95f}, lanternEmitterRadius{.18f};
        float windowSpread{.07f};
    };
    struct LightingCandle {
        int red{255}, green{128}, blue{46};
        float intensity{.76f}, faithGain{.95f}, glow{1};
    };
    struct LightingDust {
        unsigned count{7};
        float speed{.014f}, variation{.018f}, drift{.51f}, shimmer{1.4f};
        float size{.075f}, spread{.065f}, brightness{230.f};
    };
#if ALPHA_PS1
struct LightingStyle {
#endif
    LightingAmbient ambient;
    LightingLantern lantern;
    LightingShadows shadows;
    float candleRadius{4.8f};
    LightingCandle candle;
    LightingDust dust;
    bool useShader{true};
    unsigned shaderPreset{};
    int priority{};

    static constexpr void editorChoices(auto&& choice) {
        choice("useShader", 1, "Slang");
        choice("useShader", 0, "CPU");
    }
};
struct TraceSite {
    int kind{};
    float x{}, y{};
    bool wall{};
};
struct ShadowCaster {};
struct Relic {
    bool chalice{};
};

struct Interactive {
    float range{1};
};

struct Candle {
    float brightness{1};
    int seed{};
    float x{}, y{13.5f / 16};
    bool enabled{true};
};
}
