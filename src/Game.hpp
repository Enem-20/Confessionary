#pragma once

#include "SceneTypes.hpp"
#include <GameSystems.hpp>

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

using Game = Alpha::Engine::Game::RegisteredApplication<Scenes, Input, Settings, GameSystems>;
}
