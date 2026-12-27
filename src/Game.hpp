#pragma once

#include "components/Movement.hpp"
#include "input/Input.hpp"
#include "scene/Coordinates.hpp"
#include "scene/SceneTypes.hpp"
#include <GameSystems.hpp>

namespace Gameplay {
struct Settings {
    static Status updateScene(Runtime& runtime, Scenes& scenes, float dt) {
        return scenes.updateSystems(runtime, dt, [](Object& object) {
            return object.getComponent<Components::Movement>() != nullptr;
        });
    }
    static constexpr float pixelsPerUnit = Coordinates::pixelsPerUnit;
    static constexpr auto sceneVariable = "CONFESSIONARY_SCENE";
};

using Game = Alpha::Engine::Game::RegisteredApplication<Scenes, Input, Settings, GameSystems>;
}
