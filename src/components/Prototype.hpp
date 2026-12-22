#pragma once

namespace Gameplay::Components {
struct View2D {
    float halfHeight{5}, r{}, g{}, b{}, cameraZ{-10}, fov{};
    bool sky{};
    float originY{120};
    int player{}, priority{};
};
struct PlayerBody {
    float width{.5f}, height{.5f}, offsetX{}, offsetY{}, radius{};
};
struct Interactor {
    int mode{};
    float radius{1};
};
struct SpriteOffset {
    float dx{}, dy{}, dw{}, dh{}, z{};
};
struct InteractionText {
    float offset{.527f}, size{2};
    int player{-1};
};
struct ViewportPanel {};
struct DialoguePanel {
    bool autoStart{true};
    int player{};
};
struct Pounce {};
struct Campfire {
    float offset{};
};
struct HeightLayer {};
struct LitSprite {};
struct Inactive {
    bool value{true};
};
struct FollowPath {
    float speed{1};
    bool rotate{};
    float turnSpeed{180};
};
struct Light2D {
    int kind{3};
    float r{1}, g{1}, b{1}, intensity{1}, inner{}, radius{1};
};
struct LightCone {
    float angleOffset{}, width{1}, radius{5};
};
struct Flicker {
    float radiusDelta{.5f}, intensityDelta{.3f}, rate{1}, secondary{.35f};
};
}
