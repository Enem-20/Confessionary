#pragma once

#include "components/Spirituality.hpp"
#include "ConfessionPanel.hpp"
#include "service/Service.hpp"
#include <Alpha/Engine/DialogueInput.hpp>

namespace Gameplay {
struct ConfessionController {
    using Nodes = ConfessionPanel::Nodes;
    using Area = ConfessionPanel::Area;

    static void update(ConfessionPanel& panel, Service& g, Components::Spirituality& faith, Area area,
                       const Alpha::Engine::UI::DialogueInput& d, bool reachable, unsigned nearby, bool clean) {
        panel.layout.resize(area, 1060, 720);
        int n = g.phase == Phase::Result ? 1 : int(g.story.choices());
        auto hit = [&](Area r) { return d.click && r.hit(d.x, d.y); };
        if (d.language || (g.talking() && hit(panel.sub(Nodes::language, n)))) {
            g.switchLanguage();
            return;
        }
        if (d.inspect || (!g.talking() && hit(panel.inspect()))) {
            g.inspect(nearby);
            return;
        }
        if (g.inspected) {
            if (d.cancel || hit(panel.action(0)))
                g.dismiss();
            else if (hit(panel.action(1)))
                g.inspect(0);
            else if (d.remove || d.primary || hit(panel.action(2)))
                g.clean(clean);
            return;
        }
        if (d.enter || (d.primary && !g.inside) || (g.inside && d.cancel) ||
            (g.talking() && hit(panel.sub(Nodes::leave, n)))) {
            g.toggle(reachable);
            panel.focus = 0;
            panel.hover = -1;
            return;
        }
        if (!g.inside) return;
        if (g.phase == Phase::Intrusion) {
            if (d.confirm || hit(panel.action(0))) g.proceed();
            return;
        }
        if (!g.talking() || !n) return;
        panel.hover = -1;
        if (d.hover)
            for (int i = 0; i < n; ++i)
                if (panel.row(i, n).hit(d.x, d.y)) panel.hover = i;
        if (g.phase == Phase::Result) {
            if (d.confirm || (d.click && panel.hover >= 0)) g.proceed();
            return;
        }
        if (d.up || d.down) panel.focus = (panel.focus + n + (d.up ? -1 : 1)) % n;
        int selected = d.click ? panel.hover : d.confirm ? panel.focus : d.number - (3 - n);
        if (selected >= 0 && selected < n) {
            g.choose(selected, faith);
            panel.focus = 0;
            panel.hover = -1;
        }
    }
};
}
