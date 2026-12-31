#include "GameSession.hpp"
#include "FixedDevice.hpp"
#include "FixedAssets.hpp"
#include "Game.hpp"
#include <optional>
#include <memory>

namespace Mobile {
using namespace Alpha::Engine;
namespace {
Touch touch;
struct Input {
    Gameplay::Input source;
    const Gameplay::Commands& read(Runtime& runtime, Gameplay::Scenes& scenes) {
        source.read(runtime, scenes);
        bool primary = true;
        source.frame.players.eachCommand([&](Gameplay::PlayerCommands& p) {
            if (!primary) return;
            primary = false;
            p.dialogue = UI::DialogueInput::keyboard(touch);
            p.applyPad(touch.pad(), touch.stick(), touch.look());
        });
        return source.frame;
    }
};
using Church = Game::RegisteredApplication<Gameplay::Scenes, Input, Gameplay::Settings, Gameplay::GameSystems>;
struct Session {
    Android::Surface display;
    std::optional<Runtime> runtime;
    Church game;
};
std::unique_ptr<Session> session;
}
Touch& controls() { return touch; }
Status start(const unsigned char* data, unsigned size, const char* saves) {
    if (session || !data || !size) return fail("Invalid Confessionary startup");
    session.reset(new (std::nothrow) Session);
    if (!session) return fail("Cannot allocate game");
    touch.cancel();
    Android::setArchive(data, size);
    Android::attach(&session->display);
    Android::saveDirectory(saves);
    auto runtime = Runtime::create(gameConfig());
    if (!runtime) return fail(runtime.error());
    return session->game.start(session->runtime.emplace(std::move(*runtime)));
}
Status frame(std::uint32_t* pixels, int width, int height, int stride, float dt) {
    if (!session || !session->runtime || !pixels || height < 240 || width < height*4/3 || stride < width)
        return fail("Invalid game surface");
    auto& surface = session->display;
    surface.width = height * 4 / 3;
    surface.height = height;
    surface.stride = stride;
    const int left = (width - surface.width) / 2;
    surface.pixels = pixels + left;
    touch.resize(width, height);
    surface.pad = touch.pad();
    for (int y = 0; y < height; ++y) {
        auto* line = pixels + y * stride;
        std::fill(line, line + left, 0xff120e10u);
        std::fill(line + left + surface.width, line + width, 0xff120e10u);
    }
    auto status = session->game.frame(*session->runtime, dt);
    surface.pixels = nullptr;
    if (!status) return status;
    touch.draw(pixels, stride);
    touch.endFrame();
    return {};
}
Point2D player() {
    auto& scenes = session->game.scenes;
    for (unsigned i = 0; i < scenes.objectCount(); ++i) {
        auto* object = scenes.object(*session->runtime, i);
        if (object && object->getComponent<Gameplay::Components::PlayerInput>()) {
            auto pos = object->transform().position;
            return {pos.x, pos.y};
        }
    }
    return {};
}
void stop() {
    session.reset();
    Android::attach(nullptr);
    Android::saveDirectory(nullptr);
    Android::setArchive(nullptr, 0);
}
}
