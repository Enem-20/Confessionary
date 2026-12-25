#pragma once

#include "scene/SceneTypes.hpp"
#include <GameSystems.hpp>

namespace Gameplay {
struct Settings {
    static Status prepareScene(const Scenes::Pending& pending, Scenes::BodyBudget& budget) {
        return MovementSystem::prepare(pending, budget);
    }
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
