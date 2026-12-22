#pragma once

#include "CameraSystem.hpp"
#include "ConfessionSystem.hpp"
#if ALPHA_GAME_OPTIONAL_SCENES
#include "LayerSystem.hpp"
#include "InteractionSystem.hpp"
#endif

namespace Gameplay {
struct Settings {
    static Status updateScene(Runtime& runtime, Scenes& scenes, float dt) {
        return scenes.updateSystems(runtime, dt, [](Object& object) {
            return object.getComponent<Components::Movement>() != nullptr;
        });
    }
    static constexpr float pixelsPerUnit = 10;
    static constexpr auto sceneVariable = "CONFESSIONARY_SCENE";
};

using Game = Alpha::Engine::Game::SceneApplication<Scenes, Input, Settings,
    ViewSystem,
#if ALPHA_GAME_OPTIONAL_SCENES
    PathSystem,
#endif
    MovementSystem, ServiceSystem, CameraSystem, VisionSystem, SpriteSystem,
#if ALPHA_GAME_OPTIONAL_SCENES
    LayerSystem, DialogueSystem, InteractionSystem,
#endif
    ConfessionSystem>;
}
