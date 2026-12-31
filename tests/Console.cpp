#include "components/Service.hpp"
#include "components/Spirituality.hpp"
#include "input/Commands.hpp"
#include "confession/ConfessionView.hpp"
#include "PortableContracts.hpp"
#include "confession/ConfessionController.hpp"
#include <Alpha/Engine/FixedVisibility2D.hpp>
#include <cstdio>

using namespace Gameplay;
using namespace Alpha::Engine;

int main() {
    if (!portableContracts()) return 19;
    FixedVisibility2D<2> sight;
    if (!sight.add({2, 0}, {1, 1}) || !sight.add({0, -3}, {1, 1})) return 16;
    if (sight.fraction({2, 0}) != .5f || sight.fraction({0, -4}) != .5f || sight.fraction({0, 0}) != 1 ||
        sight.fraction({2, 3}) != 1)
        return 17;
    sight.move({4, 0});
    if (sight.fraction({-4, 0}) != .25f || sight.fraction({0, 1}) != 1) return 18;
    UI::GameCanvas canvas;
    ConfessionView panel;
    GameFrame frame;
    if (!panel.load() || !panel.panel.mount(canvas)) return 1;
    panel.panel.layout.resize({0, 0, 320, 240}, 1060, 720);
    auto inspect = panel.panel.inspect();
    auto history = panel.panel.sub(ConfessionPanel::Nodes::historyTitle, 3);
    if (inspect.x != 166 || inspect.y != 29 || history.x != 23 || history.y != 84) return 21;
    auto first = panel.panel.row(0, 3);
    auto last = panel.panel.row(2, 3);
    if (first.y != 157 || last.y != 201 || first.w != 286 || last.h != 19) return 20;
    // Changing only the forecast must invalidate the cached glyph commands.
    {
        Service g;
        auto forecast = [&](int demons) {
            g.configure({.visitors = 3, .minimum = demons, .maximum = demons});
            frame.begin();
            if (!panel.draw(frame, g, 50, false, 0, false, [](auto, unsigned) { return true; })) return 0u;
            unsigned signature = 1;
            const auto view = frame.frame();
            for (unsigned i = 0; i < view.count; ++i) {
                const auto& command = view.commands[i];
                signature = signature * 31 + command.u + (unsigned(command.v) << 8);
            }
            return signature;
        };
        const unsigned one = forecast(1), two = forecast(2);
        if (!one || !two || one == two || two != forecast(2)) return 22;
    }
    unsigned maximum{}, pages{}, portraits{};
    for (bool ru : {false, true}) {
        for (unsigned root : Confessions::roots) {
            for (auto visitor : {Visitor::Parishioner, Visitor::Penitent, Visitor::Impostor}) {
                for (int route = 0; route < 4; ++route) {
                    Service g;
                    Components::Spirituality faith;
                    Components::Service config;
                    config.chance = 1;
                    config.streak = 1;
                    if (!g.start(config, faith, root + route)) return 2;
                    g.sites.push_back({{}, 0, true});
                    g.visitor = visitor;
                    g.tick(Service::arrival, faith.value);
                    if (!g.story.start(root)) return 3;
                    auto key = [&](GameButton b) {
                        ConfessionController::update(
                            panel.panel, g, faith, {0, 0, 320, 240},
                            UI::DialogueInput::fromPad({0, static_cast<unsigned short>(b)}), true, 0, false);
                    };
                    key(GameButton::Cross);
                    if (ru) key(GameButton::L1);
                    if (g.story.secondLanguage() != ru) return 4;
                    auto draw = [&] {
                        auto expected = portraits + unsigned(g.talking());
                        frame.begin();
                        if (!panel.draw(frame, g, faith.value, true, 0, false, [&](auto area, unsigned) {
                                ++portraits;
                                return frame.fill(area.x, area.y, area.w, area.h, portraits);
                            })) {
                            std::printf("overflow at %u, language %d, route %d phase %d\n", g.story.id(), ru,
                                        route, int(g.phase));
                            return false;
                        }
                        if (portraits != expected) return false;
                        maximum = std::max(maximum, frame.frame().count);
                        ++pages;
                        return frame.frame().count + 80 <= GameLimits::drawCommands;
                    };
                    if (!draw() || !draw()) return 5;
                    if (route < 2) {
                        key(GameButton::Cross);
                        if (g.phase != Phase::Listening || g.story.id() == root || !draw()) return 6;
                        if (route) key(GameButton::Down);
                    } else
                        key(route == 2 ? GameButton::Down : GameButton::Up);
                    key(GameButton::Cross);
                    if (g.phase != Phase::Result ||
                        g.succeeded != ((route % 2 == 1) == (visitor == Visitor::Impostor)) || !draw())
                        return 7;
                    key(GameButton::R1);
                    if (!g.inspected || !draw()) return 8;
                    key(GameButton::Circle);
                    key(GameButton::Cross);
                    g.tick(Service::departure, faith.value);
                    g.tick(Service::arrival, faith.value);
                    if (!draw()) return 9;
                    if (g.phase == Phase::Intrusion) {
                        key(GameButton::Cross);
                        g.tick(Service::departure, faith.value);
                        g.tick(Service::arrival, faith.value);
                    }
                    if (g.position != 2 || g.phase != Phase::Listening || !draw()) return 10;
                    if (ru) key(GameButton::L1);
                }
            }
        }
    }
    Service service;
    Components::Spirituality faith;
    Components::Service config;
    config.chance = 1;
    if (!service.start(config, faith, 99)) return 11;
    service.sites.push_back({{}, 0, false});
    service.toggle(true);
    for (int i = 0; i < 50; ++i) {
        service.tick(Service::arrival, faith.value);
        if (service.phase != Phase::Listening || service.round != 1 + i / 5) return 12;
        service.choose(service.visitor == Visitor::Impostor ? 2 : 1, faith);
        if (!service.succeeded || !service.leftBehind || !service.spirit.effects.valid()) return 13;
        service.toggle(true);
        service.inspect(service.leftBehind);
        service.clean(false);
        if (!service.inspected) return 14;
        service.clean(true);
        if (service.inspected || service.spirit.find(service.leftBehind)) return 15;
        service.toggle(true);
        service.proceed();
        service.tick(Service::departure, faith.value);
    }
    std::printf("%u screens, max %u UI commands\n", pages, maximum);
}
