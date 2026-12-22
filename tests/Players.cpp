#include "../src/components/Church.hpp"
#include <SceneComponents.hpp>
#include <PlayModules.hpp>
#include <Alpha/Engine/GameLoop.hpp>
#include <SDL3/SDL.h>
#include <array>
#include <cmath>
#include <iostream>
#include <memory>

namespace {
using namespace Alpha::Engine;
using namespace Alpha::Engine::Levels;

struct Pad {
    SDL_JoystickID id{};
    SDL_Joystick* device{};

    bool open(int port) {
        SDL_VirtualJoystickDesc desc{};
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.name = "Confessionary test controller";
        desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
        desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        id = SDL_AttachVirtualJoystick(&desc);
        if (!id) return false;
        device = SDL_OpenJoystick(id);
        return device && SDL_SetJoystickPlayerIndex(device, port);
    }
    bool button(SDL_GamepadButton button, bool pressed) {
        return SDL_SetJoystickVirtualButton(device, button, pressed);
    }
    ~Pad() {
        if (device) SDL_CloseJoystick(device);
        if (id) SDL_DetachVirtualJoystick(id);
    }
};

Status checkPlayers(Runtime& runtime, const Editor::PlayApi* api) {
    Pad pads[3];
    for (int i = 0; auto& pad : pads)
        if (!pad.open(i++)) return fail(SDL_GetError());

    const Component movement{"Movement", {{"speed", 5}, {"acceleration", 1000}, {"deceleration", 1000}}};
    const Component first[]{movement, {"PlayerInput", {{"player", 0}}}};
    const Component second[]{movement, {"PlayerInput", {{"player", 1}}}};
    const Component third[]{movement, {"PlayerInput", {{"player", 2}}}};
    const Component automatic[]{movement, {"Velocity", {{"x", 25}}}};
    const Component free[]{{"Velocity", {{"y", 25}}}};
    const Component service[]{{"Service", {}}, {"Spirituality", {{"value", 65}}}};
    auto place = [](const char* name, Role role, float x, float y, const auto& components) {
        return Placement{.name = name, .role = role, .x = x, .y = y, .rectangle = {},
                         .components = components, .componentCount = unsigned(std::size(components))};
    };
    const Placement objects[]{
        place("Third", Role::Rectangle, 240, 60, third),
        place("First", Role::Rectangle, 40, 60, first),
        place("Second", Role::Rectangle, 120, 60, second),
        place("Automatic", Role::Rectangle, 80, 160, automatic),
        place("Free", Role::Rectangle, 200, 160, free),
        place("Service", Role::Rectangle, 160, 120, service)
    };
    const Level scene{"Players", objects, std::size(objects)};
    std::unique_ptr<void, decltype(api->destroy)> game(api->create(&scene, 1, 0), api->destroy);
    if (!game) return fail("Cannot create multiplayer test");
    if (auto status = api->start(game.get(), runtime); !status) return status;

    struct Offset { float x, y; };
    using Displacements = std::array<Offset, std::size(objects)>;
    unsigned frame{};
    auto step = [&](float dt, Displacements expected) -> Status {
        ++frame;
        SDL_UpdateJoysticks();
        SDL_UpdateGamepads();
        if (auto status = api->frame(game.get(), runtime, dt); !status) return status;
        for (unsigned i = 0; i < scene.count; ++i) {
            auto* obj = api->object(game.get(), runtime, i);
            if (!obj) return fail(std::string("Missing object ") + objects[i].name);
            const auto& p = obj->transform().position;
            float x = objects[i].x + expected[i].x, y = objects[i].y + expected[i].y;
            if (std::abs(p.x - x) < .01f && std::abs(p.y - y) < .01f) continue;
            std::cerr << objects[i].name << " frame " << frame << " expected (" << x << ", " << y
                      << "), got (" << p.x << ", " << p.y << ")\n";
            return fail("Unexpected displacement");
        }
        return {};
    };
    if (!pads[0].button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, true) ||
        !pads[1].button(SDL_GAMEPAD_BUTTON_DPAD_UP, true) ||
        !pads[2].button(SDL_GAMEPAD_BUTTON_DPAD_LEFT, true))
        return fail(SDL_GetError());
    if (auto s = step(.01f, {{{}, {}, {}, {}, {0, .25f}, {}}}); !s) return s;
    if (auto s = step(.01f, {{{-1, 0}, {1, 0}, {0, -1}, {.5f, 0}, {0, .5f}, {}}}); !s) return s;
    if (!pads[0].button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, false) ||
        !pads[2].button(SDL_GAMEPAD_BUTTON_DPAD_LEFT, false) ||
        !pads[2].button(SDL_GAMEPAD_BUTTON_DPAD_DOWN, true))
        return fail(SDL_GetError());
    if (auto s = step(.04f, {{{-1, 2}, {1, 0}, {0, -3}, {1.5f, 0}, {0, 1.5f}, {}}}); !s) return s;
    auto* actor = api->object(game.get(), runtime, 4);
    if (!actor) return fail("Missing dynamic actor");
    using namespace Gameplay::Components;
    if (!actor->addComponent(PlayerInput{1}) || !actor->addComponent(Movement{5, 1000, 1000}))
        return fail("Cannot add movement at runtime");
    if (auto s = step(.02f, {{{-1, 3}, {1, 0}, {0, -4}, {2, 0}, {0, .5f}, {}}}); !s) return s;
    if (auto s = actor->removeComponent<Movement>(); !s) return s;
    if (auto s = step(.02f, {{{-1, 4}, {1, 0}, {0, -5}, {2.5f, 0}, {0, 1}, {}}}); !s) return s;
    if (!actor->addComponent(Movement{5, 1000, 1000})) return fail("Cannot restore movement");
    return step(.02f, {{{-1, 5}, {1, 0}, {0, -6}, {3, 0}, {}, {}}});
}
}

int main(int argc, char** argv) {
    auto bin = Alpha::Engine::detail::executableDirectory(argv[0]);
    if (!bin) {
        std::cerr << bin.error() << '\n';
        return 1;
    }
    Editor::PlayModules modules(*bin);
    return Game::launch(argc, argv, "Confessionary", [&](Runtime& runtime, const Game::Launch&) -> Status {
        auto api = modules.load();
        if (!api) return fail(api.error());
        if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) return fail(SDL_GetError());
        auto result = checkPlayers(runtime, *api);
        SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
        return result;
    });
}
