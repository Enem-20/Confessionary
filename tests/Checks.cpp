#include "components/CameraFollower.hpp"
#include "components/Movement.hpp"
#include "components/Obstacle.hpp"
#include "components/Spirituality.hpp"
#include "movement/Controller.hpp"
#include "camera/CameraFollow.hpp"
#include "service/Service.hpp"
#include "movement/BoundaryShapes.hpp"
#include "PortableContracts.hpp"
#include <Alpha/Engine/Visibility2D.hpp>
#include <Alpha/Engine/Controller2D.hpp>
#include "confession/ConfessionPanel.hpp"
#include "input/Commands.hpp"
#include "movement/MotionPlan.hpp"
#include <GameDialogue.hpp>
#include <Alpha/Engine/DialogueView.hpp>
#include <Alpha/Engine/JsonUI.hpp>
#if ALPHA_GAMEPAD
#include <Alpha/Engine/Gamepad.hpp>
#include <SDL3/SDL.h>
#endif
#if ALPHA_PHYSICS_3D && !ALPHA_PORTABLE_3D
#include <Alpha/Engine/Physics3D.hpp>
#endif
#include <cstdio>
#include <set>

using namespace Gameplay;
static_assert(motionPlan(false, false, false, false, true) == MotionPlan::Level);
static_assert(motionPlan(false, false, false, true, false) == MotionPlan::FixedStep);
static_assert(motionPlan(false, true, false, false, false) == MotionPlan::Sync);
static_assert(motionPlan(true, true, true, false, false) == MotionPlan::FixedStep);
static_assert(motionPlan(true, false, false, false, true) == MotionPlan::FixedStep);
using Physics = Alpha::Engine::Physics::Controller2D;
using Dialogue = Alpha::Engine::Dialogue;
inline constexpr auto boundary = boundaryShape({});
static_assert(boundary.size() >= 3);

bool dialogue() {
    Dialogue story;
    if (!DialogueAssets::load(story))
        return false;
    for (int language = 0; language < 2; ++language) {
        std::set<std::string> nodes, endings;
        for (int branch = 0; branch < 27; ++branch) {
            story.start();
            int route = branch;
            int choices = 0;
            for (int step = 0; story.active() && step < 100; ++step) {
                nodes.insert(story.id());
                if (story.text().empty() || story.line().speaker.empty())
                    return false;
                if (story.choices()) {
                    if (story.choices() != 3)
                        return false;
                    story.select(route % 3);
                    route /= 3;
                    ++choices;
                } else if (story.last() && story.line().next.empty())
                    endings.insert(story.id());
                auto line = story.text();
                auto selected = story.selected();
                story.switchLanguage();
                if (story.text().empty() || selected != story.selected())
                    return false;
                story.switchLanguage();
                if (line != story.text())
                    return false;
                story.advance();
            }
            if (story.active() || choices != 3)
                return false;
        }
        if (nodes.size() != 18 || endings.size() != 3)
            return false;
        story.switchLanguage();
    }
    return true;
}

bool movement() {
    Physics::World world;
    Physics controller{{16, 15.5f}};
    controller.spawn(world, {1.15f, 1.6825f});
    controller.boundary(world, {}, boundary);
    controller.obstacle(world, {1.12f, 5.78f}, Components::Obstacle{-.02f, -1.33f, 2.63f, 1.22f});
    controller.obstacle(world, {-4, 0}, Components::Obstacle{0, 0, 1.75f, .75f, true});
    auto move = [&](Alpha::Engine::Point2D input, int count) {
        for (int i = 0; i < count; ++i) {
            controller.steer(input, Components::Movement{}, .02f);
            world.step(.02f);
        }
    };
    move({0, 1}, 300);
    if (std::abs(controller.position().y - 3.62f) > .015f)
        return false;
    controller.teleport({-4, -1});
    move({0, 1}, 300);
    if (std::abs(controller.position().y + .595f) > .015f)
        return false;
    controller.teleport({0, 0});
    move({1, 1}, 30);
    if (std::abs(controller.velocity.length() - 1) > .001f)
        return false;
    move({}, 25);
    if (controller.velocity.length() > .001f)
        return false;
    move({-1, 0}, 900);
    return std::abs(controller.position().x + 12.79f) < .03f;
}

bool panelHierarchy() {
    ConfessionPanel panel;
    auto& layout = panel.layout;
    layout.resize({0, 0, 1060, 720}, 1060, 720);
    if (!layout.load() || panel.inspect().x != 782) return false;
    std::string changed = ConfessionPanel::Nodes::source();
    auto pos = changed.find(R"("service")", changed.find(R"("inspect")"));
    if (pos == std::string::npos) return false;
    changed.replace(pos, 9, R"("spirit")");
    if (!layout.load(changed) || panel.inspect().x != 32) return false;
    if (layout.load(R"({"paper":{}})") || panel.inspect().x != 32) return false;
    auto history = panel.sub(ConfessionPanel::Nodes::historyTitle, 3);
    auto shortHistory = panel.sub(ConfessionPanel::Nodes::historyTitle, 1);
    return shortHistory.y == history.y + 49;
}

bool keyboardInput() {
    struct Window {
        bool isKeyDown(int code) const { return code == 7 || code == 8; }
        bool isKeyPressed(int code) const { return code == 62 || code == 9; }
        struct Mouse { float x, y; bool inside, pressed, down, released; } mouse{11, 23, true, true, true, false};
        const Mouse* pointer() const { return &mouse; }
    } window;
    PlayerCommands c;
    c.keyboard(window, 0, false);
    auto pointer = c.dialogue.pointer();
    if (c.scene != 4 || !c.interacting || !c.dialogue.inspect || c.motion.direction.x != 1 ||
        !pointer.hover || !pointer.click || pointer.x != 11 || pointer.y != 23) return false;
    c.motion.keyboard(window, {.left = {7, 79}, .right = {4, 80}});
    return c.motion.direction.x == -1 && c.motion.direction.y == 0;
}

bool splitKeyboard() {
    struct Keys {
        bool isKeyDown(int code) const { return code == 7 || code == 80; }
        bool isKeyPressed(int code) const { return code == 40 || code == 82; }
        struct Mouse { float x, y; bool inside, pressed, down, released; };
        const Mouse* pointer() const { return nullptr; }
    } keys;
    PlayerCommands first, second, solo;
    first.keyboard(keys, 0, true);
    second.keyboard(keys, 1, true);
    solo.keyboard(keys, 0, false);
    return first.motion.direction.x == 1 && second.motion.direction.x == -1 &&
           !first.dialogue.up && !first.dialogue.confirm && second.dialogue.up &&
           second.dialogue.confirm && solo.dialogue.confirm && solo.motion.direction.x == 0;
}

bool sharedPanels() {
    namespace UI = Alpha::Engine::UI;
    UI::GameCanvas canvas;
    UI::JsonScreen overlay(canvas);
    {
        ConfessionPanel panel;
        if (!panel.layout.load() || !panel.mount(canvas)) return false;
        panel.layout.resize({0, 0, 1280, 800}, 1060, 720);
        auto r = panel.inspect();
        auto* inspect = canvas.widget("Confession", "inspect");
        if (!inspect || !r.w) return false;
        inspect->getComponent<UI::RectTransform>()->visible = false;
        if (panel.inspect().w || panel.widgets.enabled("inspect")) return false;
        panel.widgets.progress("spiritBar", {.value=.65f});
        panel.widgets.caption("spiritTitle", "Church spirit", 0xffffffff, 17);
        if (!overlay.open(R"({"type":"Canvas","screen":"overlay","children":[
            {"type":"ProgressBar","id":"copy","width":100,"height":10,"readFrom":"Confession#spiritBar.ProgressBar.value"},
            {"type":"Label","text":"Faith","writeTo":"Confession#spiritTitle.Label.text"}
        ]})")) return false;
        if (!canvas.frame(1280, 800, {}, [](int,int,int,int,unsigned){return true;})) return false;
        if (overlay.find("copy")->getComponent<UI::ProgressBar>()->value != .65f ||
            panel.widgets.caption("spiritTitle", "Church spirit", 0xffffffff, 17).text != "Faith") return false;
    }
    if (canvas.widget("Confession")) return false;
    overlay.close();
    Dialogue story;
    UI::DialogueView view;
    if (!DialogueAssets::load(story) || !view.load(DialogueAssets::layout) ||
        !view.mount(canvas, "Dialogue", story) || !story.start()) return false;
    auto* words = canvas.widget("Dialogue", "DialogueText");
    if (!words || !words->getComponent<UI::Label>() || !canvas.widget("Dialogue", "DialogueOptionButton")) return false;
    view.fit({0,0,1280,800}, story);
    words->getComponent<UI::RectTransform>()->x += 10;
    auto original = view.words.x;
    view.fit({0,0,1280,800}, story);
    return view.words.x == original + 10;
}

bool layout() {
    if (!sharedPanels()) return false;
    Alpha::Engine::UI::WidgetLayout ui;
    if (!ui.load(DialogueAssets::layout))
        return false;
    Alpha::Engine::UI::WidgetArea screen{0, 0, 1280, 800};
    auto name = ui.place("Name", screen, 1);
    auto text = ui.place("DialogueText", screen, 1);
    auto panel = ui.place("DialogueOptionsPanel", screen, 1);
    auto centre = ui["DialogueOptionsPanel"].row(panel, 1, 3, ui["DialogueOptionButton"].sizeDelta[1], 1);
    return ui.scale(.5f) == 1 && ui["Name"].minFontSize == 18 && !ui["Name"].wrapText && name.w == 320 &&
           text.x == 320 && text.w == 960 && text.h == 400 && centre.y == 585 && centre.h == 30 &&
           centre.w == 1280 && !ui["NextButton"].visible && !ui.load(R"({"self":{"parent":"self"}})");
}

bool dynamics() {
    Physics::World scene;
#if ALPHA_PORTABLE_2D
    using S = Physics::S;
    Physics::Body floor, disc;
    floor.position[1] = S(5);
    floor.inverseMass = S{};
    floor.half[0] = S(5);
    floor.half[1] = disc.radius = S(.5f);
    if (scene.insert(floor) == Physics::World::invalid)
        return false;
    auto item = scene.insert(disc);
    if (item == Physics::World::invalid)
        return false;
    for (int i = 0; i < 240; ++i)
        scene.step(1.f / 60);
    if (std::abs(float(scene.at(item).position[1]) - 4) > .025f)
        return false;
#else
    auto floor = scene.create({0, 5});
    auto item = scene.create({0, 0}, b2_dynamicBody);
    Physics::World::rectangle(floor, {10, 1}, Physics::World::surface());
    Physics::World::disc(item, .5f, Physics::World::surface());
    for (int i = 0; i < 240; ++i)
        scene.step(1.f / 60);
    if (std::abs(b2Body_GetPosition(item).y - 4) > .025f)
        return false;
#endif
#if ALPHA_PHYSICS_3D && !ALPHA_PORTABLE_3D
    using Body = reactphysics3d::BodyType;
    Alpha::Engine::Physics::World3D world;
    auto* base = world.create({0, -.5f, 0}, {0, 0, 0}, {10, 1, 10}, Body::STATIC);
    auto* cube = world.create({-2, 3, 0}, {0, 0, 0}, {1, 1, 1}, Body::DYNAMIC);
    auto* ball = world.create({2, 2, 0}, {0, 0, 0}, {1, 1, 1}, Body::DYNAMIC, true);
    for (int i = 0; i < 240; ++i)
        world.step(1.f / 60);
    if (std::abs(base->getTransform().getPosition().y + .5f) > .001f ||
        std::abs(ball->getTransform().getPosition().y - .5f) > .04f ||
        std::abs(cube->getTransform().getPosition().y - .5f) > .04f)
        return false;
#endif
    return true;
}

#if ALPHA_GAMEPAD

bool controllerInput() {
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
        return false;
    SDL_VirtualJoystickDesc desc{};
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    desc.name = "Confessionary Test Controller";
    auto id = SDL_AttachVirtualJoystick(&desc);
    auto* joystick = SDL_OpenJoystick(id);
    if (!joystick)
        return false;
    bool passed{};
    {
        Alpha::Engine::Gamepad pad;
        // The physical controller may already occupy port 0.
        const int player = SDL_GetJoystickPlayerIndex(joystick);
        auto read = [&] { return pad.readPort(player < 0 ? 0u : unsigned(player)); };
        auto idle = read();
        SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFTY, -32768);
        SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_NORTH, true);
        SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_RIGHTX, 32767);
        SDL_UpdateJoysticks();
        auto event = read();
        auto held = read();
        passed = !idle.northPressed && event.stick.y > .98f && event.aim.x > .98f && event.northPressed &&
                 event.northDown && !held.northPressed && held.northDown;
        auto fromPad = [](Alpha::Engine::GameInput pad) {
            PlayerCommands commands;
            commands.applyPad(pad);
            return commands;
        };
        auto key = [&](SDL_GamepadButton button, bool down) {
            SDL_SetJoystickVirtualButton(joystick, button, down);
            SDL_UpdateJoysticks();
            return fromPad(read().buttons);
        };
        passed &= fromPad(event.buttons).dialogue.enter;
        key(SDL_GAMEPAD_BUTTON_NORTH, false);
        auto check = [&](SDL_GamepadButton button, auto predicate) {
            auto pressed = key(button, true);
            auto held = key(button, true);
            auto released = key(button, false);
            return predicate(pressed.dialogue) && !predicate(held.dialogue) && !predicate(released.dialogue);
        };
        passed &= check(SDL_GAMEPAD_BUTTON_SOUTH, [](auto d) { return d.primary && d.confirm; });
        passed &= check(SDL_GAMEPAD_BUTTON_EAST, [](auto d) { return d.cancel; });
        passed &= check(SDL_GAMEPAD_BUTTON_WEST, [](auto d) { return d.remove; });
        passed &= check(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, [](auto d) { return d.language; });
        passed &= check(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, [](auto d) { return d.inspect; });
        passed &= check(SDL_GAMEPAD_BUTTON_DPAD_UP, [](auto d) { return d.up; });
        passed &= check(SDL_GAMEPAD_BUTTON_DPAD_DOWN, [](auto d) { return d.down; });
        passed &= key(SDL_GAMEPAD_BUTTON_DPAD_LEFT, true).motion.direction.x == -1;
        key(SDL_GAMEPAD_BUTTON_DPAD_LEFT, false);
        passed &= key(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, true).motion.direction.x == 1;
        key(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, false);
    }
    SDL_CloseJoystick(joystick);
    SDL_DetachVirtualJoystick(id);
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
    return passed;
}
#endif

bool visibility() {
    using namespace Alpha::Engine;
    Visibility2D vision;
    Occluder2D wall[]{{{2, 0}, {.25f, 1}}, {{-2, 0}, {.25f, 1}}};
    vision.cast({}, wall, 10);
    auto sees = [&](Point2D target) { return vision.sees(target, {1, 0}, .6f, 10, 1); };
    return sees({1, 0}) && sees({-.5f, 0}) && !sees({3, 0}) && !sees({-3, 0}) && !sees({0, 2}) &&
           !sees({11, 0}) && sees({3, 3}) && !vision.clear({-3, 0});
}

bool serviceFlow() {
    Components::Service rules;
    auto win = resolveChoice(true, true, 99, rules.streak - 1, rules);
    auto loss = resolveChoice(true, false, 1, rules.streak - 1, rules);
    if (!win.succeeded || !win.blessed || win.streak || win.faith != 100 ||
        loss.succeeded || loss.blessed || loss.streak || loss.faith != 0) return false;
    Service game;
    Components::Spirituality faith{65};
    game.sites.push_back({{}, 0, false});
    if (!game.start({.chance = 1}, faith, 37) || game.forecast(faith.value) != 2 ||
        game.story.entries().size() != 5)
        return false;
    const auto original = game.config;
    const auto visitor = game.visitor;
    game.configure({.visitors = 0, .brightness = 7.75f});
    if (game.config.brightness != 7.75f || game.config.visitors != 1 || game.roundSize() != original.visitors ||
        game.visitor != visitor || game.position != 1) return false;
    game.configure(original);
    Alpha::Engine::UI::WidgetLayout ui;
    if (!ui.load(Confessions::ConfessionLayout::source()) || !ui.contains("history"))
        return false;
    for (auto& entry : game.story.entries()) {
        for (bool liar : {false, true}) {
            if (!game.story.start(entry) || game.story.choices() != 3)
                return false;
            auto reply = game.story.line().replies[0];
            if (!game.story.advance(liar).empty() || game.story.id() != (liar ? reply.alternate : reply.next))
                return false;
            std::string_view en = game.story.text();
            game.story.switchLanguage();
            if (game.story.text() == en || game.story.choices() != 2)
                return false;
            game.story.select(liar);
            if (game.story.advance() != (liar ? "banish" : "forgive"))
                return false;
            game.story.switchLanguage();
        }
    }
    game.tick(2, faith.value);
    game.choose(1, faith);
    if (game.phase != Phase::Listening)
        return false;
    game.toggle(true);
    for (int i = 1; i <= 3; i++) {
        if (game.position != i || !game.history.empty())
            return false;
        game.choose(0, faith);
        game.choose(game.visitor == Visitor::Impostor, faith);
        if (!game.succeeded || game.blessed != (i == 3) || !game.leftBehind || game.history.size() != 2)
            return false;
        game.toggle(true);
        game.inspect(game.leftBehind);
        game.clean(false);
        if (!game.inspected)
            return false;
        game.clean(true);
        if (game.spirit.find(game.leftBehind))
            return false;
        game.toggle(true);
        game.proceed();
        game.tick(.4f, faith.value);
        game.tick(2, faith.value);
    }
    if (game.spirit.effects.size() != 1 || faith.value != 83)
        return false;
    game.choose(game.visitor == Visitor::Impostor ? 1 : 2, faith);
    if (game.succeeded || game.change != -12)
        return false;
    game.proceed();
    game.tick(.4f, faith.value);
    game.tick(2, faith.value);
    if (game.phase != Phase::Intrusion || game.position != 4 || game.spirit.effects.size() != 3)
        return false;
    game.proceed();
    game.tick(.4f, faith.value);
    game.tick(2, faith.value);
    if (game.phase != Phase::Listening || game.position != 5)
        return false;
    game.choose(game.visitor == Visitor::Impostor ? 2 : 1, faith);
    game.proceed();
    game.tick(.4f, faith.value);
    game.tick(2, faith.value);
    return game.round == 2 && game.position == 1 && game.spirit.effects.size() == 3;
}

bool cameraFollow() {
    using Alpha::Engine::Point2D;
    Alpha::Engine::CameraProjection2D view;
    Components::CameraFollower settings;
    followCamera(view, {6, -4}, settings, .25f);
    if (view.centre != Point2D{}) return false;
    followCamera(view, {8, 4}, settings, .25f);
    if (view.centre != Point2D{2, 1}) return false;
    settings.deadZoneSpeed = 2;
    followCamera(view, {2, -7}, settings, .25f);
    if (view.centre != Point2D{2, -3}) return false;
    settings.mode = 1;
    followCamera(view, {4, -1}, settings, .1f);
    if (view.centre != Point2D{3, -2}) return false;
    settings.smoothSpeed = 2;
    followCamera(view, {5, 0}, settings, .25f);
    if (view.centre != Point2D{4, -1}) return false;
    followCamera(view, {8, 0}, settings, 2);
    if (view.centre != Point2D{8, 0}) return false;
    settings.mode = 0;
    followCamera(view, {1, 2}, settings, 0);
    return view.centre == Point2D{1, 2};
}

int main() {
    if (!cameraFollow()) {
        std::puts("Camera follow test failed");
        return 3;
    }
    if (!portableContracts() || !visibility() || !serviceFlow()) {
        std::puts("Church service failed");
        return 5;
    }
#if ALPHA_GAMEPAD
    if (!controllerInput()) {
        std::puts("Gamepad input failed");
        return 4;
    }
#endif
    if (!layout() || !panelHierarchy() || !keyboardInput() || !splitKeyboard() || !dynamics()) {
        std::puts("UI or dynamics test failed");
        return 3;
    }
    std::puts("Layout and rigid bodies passed");
    if (!dialogue()) {
        std::puts("Dialogue test failed");
        return 1;
    }
    std::puts("54 dialogue paths passed");
    if (!movement()) {
        std::puts("Movement test failed");
        return 2;
    }
    std::puts("Movement, booth, walls and capsules passed");
}
