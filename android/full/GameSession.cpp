#include "GameSession.hpp"
#include "Device.hpp"
#include "Archive.hpp"
#include "Game.hpp"
#include "CameraControl.hpp"
#include "Cues.hpp"
#include <Alpha/Engine/GameLua.hpp>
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
using Systems = Gameplay::GameSystems::Prepend<CameraControl>;
using Application = Game::RegisteredApplication<Gameplay::Scenes, Input, Gameplay::Settings, Systems>;
struct Session {
    Android::Surface display;
    std::optional<Runtime> runtime;
    Application game;
    Transform menuRoot{};
    GameLua menu;
    Cues cues;
    bool audible{};
    Status navigate(int direction) {
        auto& scenes = game.scenes;
        const float args[]{float(scenes.index()), float(scenes.count()), float(direction)};
        auto next = menu.invoke("Navigate", args, 3);
        if (!next) return fail(next.error());
        if (!(*next >= 0 && *next < scenes.count())) return fail("Invalid scene selection");
        touch.cancel();
        return scenes.load(*runtime, unsigned(*next));
    }
};
std::unique_ptr<Session> session;

void doublePixels(std::uint32_t* pixels, int stride) {
    for (int y = 0; y < 480; y += 2) {
        auto* row = pixels + stride*y;
        for (int x = 319; x >= 0; --x) {
            const auto color = row[x];
            row[2*x] = row[2*x+1] = color;
        }
        std::copy_n(row, 640, row + stride);
    }
}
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
    auto open = []() -> Status {
        auto config = gameConfig();
        config.width = 320;
        config.height = 240;
        auto runtime = Runtime::create(config);
        if (!runtime) return fail(runtime.error());
        auto& active = session->runtime.emplace(std::move(*runtime));
        if (auto s = session->game.start(active); !s) return s;
        static constexpr char menu[]{
#embed "SceneMenu.lua"
        };
        if (auto s = session->menu.openEmbedded<menu>(session->menuRoot); !s) return s;
        session->audible = bool(session->cues.open(active.audio()));
        return {};
    };
    auto result = open();
    if (!result) stop();
    return result;
}
Status frame(std::uint32_t* pixels, int width, int height, int stride, float dt) {
    if (!session || !session->runtime || !pixels || height != 480 || width < 640 || stride < width)
        return fail("Invalid game surface");
    auto& surface = session->display;
    const int left = (width - 640) / 2;
    touch.resize(width, height);
    const int step = touch.sceneStep();
    const bool accept = touch.pad().down(GameButton::Cross) || step > 0;
    if (session->audible && (accept || touch.pad().down(GameButton::Circle) || step < 0))
        session->audible = bool(session->cues.play(session->runtime->audio(), accept));
    if (step) {
        if (auto s = session->navigate(step); !s) return s;
    }
    surface.width = 320;
    surface.height = 240;
    surface.stride = stride * 2;
    surface.pixels = pixels + left;
    surface.pad = touch.pad();
    surface.pointer = *touch.pointer();
    const auto previous = session->game.scenes.index();
    auto status = session->game.frame(*session->runtime, dt);
    surface.pixels = nullptr;
    if (!status) return status;
    if (previous != session->game.scenes.index()) touch.cancel();
    doublePixels(pixels + left, stride);
    for (int y = 0; y < height; ++y) {
        auto* line = pixels + y * stride;
        std::fill(line, line + left, 0xff120e10u);
        std::fill(line + left + 640, line + width, 0xff120e10u);
    }
    touch.draw(pixels, stride);
    touch.endFrame();
    return {};
}
unsigned scene() { return session->game.scenes.index(); }
unsigned sceneCount() { return session->game.scenes.count(); }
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
