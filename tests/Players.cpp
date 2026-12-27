#include "components/CameraFollower.hpp"
#include "components/ChurchSprite.hpp"
#include "components/Movement.hpp"
#include "components/PlayerInput.hpp"
#include "components/Relic.hpp"
#include "components/View2D.hpp"
#include "components/FollowPath.hpp"
#include "components/Obstacle.hpp"
#include "components/PlayerBody.hpp"
#include "components/Service.hpp"
#include "components/Spirituality.hpp"
#include <SceneComponents.hpp>
#include "rendering/ChurchSpriteBindings.hpp"
#include "rendering/CharacterAnimation.hpp"
#include <PlayModules.hpp>
#include <Alpha/Engine/GameLoop.hpp>
#include <SDL3/SDL.h>
#include <array>
#include <cmath>
#include <iostream>
#include <memory>
#include <vector>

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

Status checkSpriteBindings(Runtime& runtime) {
    using namespace Gameplay;
    const Placement props[]{{.name = "Prop", .role = Role::Rectangle},
                            {.name = "Actor", .role = Role::Rectangle}};
    const Level level{"Bindings", props, 2};
    Scenes scenes;
    scenes.source(&level, 1, 0);
    if (auto status = scenes.start(runtime); !status) return status;
    auto* prop = scenes.object(runtime, 0);
    auto* actor = scenes.object(runtime, 1);
    if (!prop || !actor) return fail("Missing sprite test objects");
    for (auto* item : {prop, actor})
        if (!item->addComponent(Components::ChurchSprite{}) || !item->addComponent(Material{}))
            return fail("Cannot attach sprite test components");
    if (!prop->addComponent(Components::Relic{}) || !actor->addComponent(Components::Movement{}))
        return fail("Cannot attach sprite roles");
    auto* art = prop->getComponent<Components::ChurchSprite>();
    ChurchSpriteBindings bindings;
    ChurchSpriteLayout layout;
    SpriteBatch2D batch;
    ChurchLighting lights;
    if (auto status = layout.add(scenes, *prop, *prop->getComponent<Rectangle>(), 0, *art, {}); !status) return status;
    if (auto status = bindings.add(1, {}); !status) return status;
    auto refresh = [&]() -> Status {
        if (auto status = bindings.sync(runtime, scenes, batch, layout); !status) return status;
        layout.refreshSprites(runtime, scenes, 1, 0, lights);
        return {};
    };
    if (auto status = refresh(); !status) return status;
    if (!bindings.relic(false) || !bindings.sheet()) return fail("Missing sprite images");
    MovementState movement;
    if (!movement.actors.append({.index = 1})) return fail("Cannot register portrait actor");
    CharacterAnimation animation;
    auto* portrait = movement.find(1);
    animation.update(bindings.characters(), movement, nullptr, portrait, false);
    if (!bindings.sheet(animation.selected)) return fail("Missing active portrait");
    portrait->active = false;
    animation.update(bindings.characters(), movement, nullptr, portrait, false);
    if (bindings.sheet(animation.selected)) return fail("Stale portrait");
    auto* relic = prop->getComponent<Components::Relic>();
    relic->chalice = true;
    if (auto status = refresh(); !status) return status;
    if (bindings.relic(false) || !bindings.relic(true)) return fail("Stale relic type");
    relic->chalice = false;
    art->order = 5;
    art->dw = 10;
    if (auto status = refresh(); !status) return status;
    const auto& item = layout.items()[0];
    if (item.depth != 5 || std::abs(item.extent().x - 4.2f) > .001f) return fail("Sprite layout was not updated");
    if (!prop->removeComponent<Components::ChurchSprite>() || !actor->removeComponent<Material>())
        return fail("Cannot remove sprite bindings");
    if (auto status = refresh(); !status) return status;
    if (item.visible || bindings.sheet() || bindings.relic(false)) return fail("Stale sprite bindings");
    if (!prop->addComponent(Components::ChurchSprite{}) || !actor->addComponent(Material{}))
        return fail("Cannot restore sprite bindings");
    if (auto status = refresh(); !status) return status;
    if (!item.visible || bindings.sheet().source != actor->getComponent<Material>() ||
        bindings.relic(false).source != prop->getComponent<Material>()) return fail("Sprite did not rebind");
    scenes.abortActivation(runtime);
    return {};
}

Status checkPlayers(Runtime& runtime, const Editor::PlayApi* api) {
    std::vector<Editor::ComponentSource> types;
    api->describe(types);
    bool found = false;
    for (const auto& type : types) {
        if (type.value.type != "Movement") continue;
        if (type.path != "src/components/Movement.hpp") return fail("Wrong Movement source");
        for (const auto& field : type.value.fields)
            if (field.name == "acceleration")
                found = field.value == Gameplay::Components::Movement{}.acceleration;
    }
    if (!found) return fail("Wrong Movement default in inspector");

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

    auto* firstActor = api->object(game.get(), runtime, 0);
    if (!firstActor || api->current(firstActor, movement, {"acceleration", -1}) != 1000)
        return fail("Scene acceleration must override the Movement default");
    if (!api->assign(firstActor, movement, {"acceleration", 12}) ||
        api->current(firstActor, movement, {"acceleration", -1}) != 12 ||
        !api->assign(firstActor, movement, {"acceleration", 1000}))
        return fail("Cannot edit Movement acceleration");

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
    if (auto s = step(.02f, {{{-1, 5}, {1, 0}, {0, -6}, {3, 0}, {}, {}}}); !s) return s;
    auto* a = api->object(game.get(), runtime, 0);
    auto* b = api->object(game.get(), runtime, 5);
    if (auto s = a->removeComponent<Movement>(); !s) return s;
    if (!a->addComponent(View2D{.priority = 1}) || !b->addComponent(View2D{.priority = 2}) ||
        !a->addComponent(CameraFollower{.mode = 0}) || !b->addComponent(CameraFollower{.mode = 0}))
        return fail("Cannot create test cameras");
    auto follows = [&](auto* camera) {
        camera->transform().position.x = 500;
        if (!api->frame(game.get(), runtime, .02f)) return false;
        return std::abs(camera->transform().position.x - 41) < .01f;
    };
    if (!follows(b)) return fail("New camera was not selected");
    a->getComponent<View2D>()->priority = 3;
    if (!follows(a)) return fail("Camera priority did not change");
    a->setActive(false);
    if (!follows(b)) return fail("Disabled camera retained focus");
    b->setActive(false);
    if (auto s = api->frame(game.get(), runtime, .02f); !s) return s;
    b->setActive(true);
    if (!follows(b)) return fail("Reactivated camera was not selected");
    b->getComponent<View2D>()->player = 1;
    if (auto s = api->frame(game.get(), runtime, .02f); !s) return s;
    if (std::abs(b->transform().position.x - 120) > .01f) return fail("Camera ignored a live player change");
    if (auto s = a->removeComponent<View2D>(); !s) return s;
    a->setActive(true);
    if (!a->addComponent(FollowPath{})) return fail("Cannot add path at runtime");
    auto pathMoves = [&] {
        a->transform().position.x = 1234;
        return api->frame(game.get(), runtime, .02f) && a->transform().position.x != 1234;
    };
    if (!pathMoves()) return fail("New path ignored");
    a->setActive(false);
    if (pathMoves()) return fail("Disabled path still moves");
    a->setActive(true);
    if (!pathMoves()) return fail("Reactivated path ignored");
    if (auto s = a->removeComponent<FollowPath>(); !s) return s;
    if (pathMoves()) return fail("Removed path still moves");

    auto* player = api->object(game.get(), runtime, 1);
    auto& x = player->transform().position.x;
    auto& wall = a->transform().position;
    wall.x = x + 6;
    wall.y = player->transform().position.y;
    if (!a->addComponent(Obstacle{.width = .2f, .height = 2})) return fail("Cannot add wall");
    if (!pads[0].button(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, true)) return fail(SDL_GetError());
    SDL_UpdateJoysticks();
    SDL_UpdateGamepads();
    auto advances = [&](bool blocked) {
        const float start = x;
        for (int i = 0; i < 8; ++i)
            if (!api->frame(game.get(), runtime, .02f)) return false;
        return blocked ? x < wall.x && x < start + 5 : x > start + 7;
    };
    if (!advances(true)) return fail("New wall did not block movement");
    wall.x += 40;
    if (!advances(false)) return fail("Moved wall left a collider");
    wall.x = x + 6;
    if (!advances(true)) return fail("Moved wall did not block movement");
    a->setActive(false);
    if (!advances(false)) return fail("Disabled wall left a collider");
    a->setActive(true);
    wall.x = x + 6;
    if (!advances(true)) return fail("Reactivated wall was ignored");
    if (auto s = a->removeComponent<Obstacle>(); !s) return s;
    if (!advances(false)) return fail("Removed wall left a collider");
    wall.x = x + 11;
    auto body = player->addComponent(PlayerBody{.radius = .8f});
    if (!body || !a->addComponent(Obstacle{.width = .2f, .height = 2})) return fail("Cannot change player shape");
    if (!advances(true)) return fail("New player radius was ignored");
    (*body)->radius = 0;
    (*body)->width = .2f;
    (*body)->height = .4f;
    (*body)->offsetX = -.7f;
    if (!advances(false)) return fail("Player retained previous shape");
    if (auto s = a->removeComponent<Obstacle>(); !s) return s;
    if (auto s = player->removeComponent<PlayerBody>(); !s) return s;
    if (!advances(false)) return fail("Removing player shape changed position");
    x = 32;
    if (!advances(false) || x > 41) return fail("Controller ignored an external transform");
    auto& location = a->transform().position;
    location.x = 190;
    location.y = 90;
    if (!a->addComponent(RigidBody2D{.gravity=0, .vx=5})) return fail("Cannot create runtime rigid body");
    if (auto s = api->frame(game.get(), runtime, .02f); !s) return s;
    if (std::abs(location.x - 191) > .01f) return fail("Runtime rigid body did not move");
    if (auto s = a->removeComponent<RigidBody2D>(); !s) return s;
    if (auto s = api->frame(game.get(), runtime, .02f); !s) return s;
    if (std::abs(location.x - 191) > .01f) return fail("Detached rigid body kept moving");
    if (auto s = b->removeComponent<Service>(); !s) return s;
    if (auto s = api->frame(game.get(), runtime, .02f); !s) return s;
    if (!a->addComponent(Service{}) || !a->addComponent(Spirituality{150})) return fail("Cannot add service");
    if (auto s = api->frame(game.get(), runtime, .02f); !s) return s;
    if (a->getComponent<Spirituality>()->value != 100) return fail("New service was not initialized");
    if (auto s = a->removeComponent<Spirituality>(); !s) return s;
    if (auto s = api->frame(game.get(), runtime, .02f); !s) return s;
    if (!a->addComponent(Spirituality{-1})) return fail("Cannot restore service");
    if (auto s = api->frame(game.get(), runtime, .02f); !s) return s;
    if (a->getComponent<Spirituality>()->value != 0) return fail("Restored service retained detached state");
    return {};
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
        if (auto status = checkSpriteBindings(runtime); !status) return status;
        if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) return fail(SDL_GetError());
        auto result = checkPlayers(runtime, *api);
        SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
        return result;
    });
}
