#include <Alpha/Engine/Game.hpp>
#include <Alpha/Engine/Display2D.hpp>

Alpha::Engine::Config Alpha::Engine::gameConfig() {
    constexpr auto display = Alpha::Engine::displaySize(1280, 800);
    return {.width = display.width, .height = display.height, .title = "Confessionary", .maxFps = 60};
}
