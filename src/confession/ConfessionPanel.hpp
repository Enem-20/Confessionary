#pragma once

#include <Alpha/Engine/PanelLayout.hpp>
#include <Alpha/Engine/PanelWidgets.hpp>

namespace Gameplay {
namespace Confessions {
#include <ConfessionLayout.inc>
}

struct ConfessionPanel {
    using Nodes = Confessions::ConfessionLayout;
    using Area = Alpha::Engine::UI::WidgetArea;
    using Node = Alpha::Engine::UI::PanelNode;
    using Layout = Alpha::Engine::UI::PanelLayout<Nodes>;

    Layout layout;
    Alpha::Engine::UI::PanelWidgets widgets;
    int focus{}, hover{-1};

    static const char* choice(int i) {
        constexpr const char* keys[]{"choice", "choice2", "choice3"};
        return i >= 0 && i < 3 ? keys[i] : "";
    }
    bool mount(Alpha::Engine::UI::GameCanvas& canvas) {
        using namespace Alpha::Engine::UI;
        return widgets.mount(canvas, "Confession", [&](auto& ui) {
            for (auto* node : {&Nodes::spirit, &Nodes::service, &Nodes::paper, &Nodes::portrait,
                               &Nodes::history, &Nodes::notice, &Nodes::choices})
                if (!ui.add(node->name, Group{.background=layout.color(*node)})) return false;
            for (auto* node : {&Nodes::speaker, &Nodes::line, &Nodes::historyTitle, &Nodes::emptyHistory,
                               &Nodes::spiritTitle, &Nodes::spiritValue, &Nodes::serviceTitle, &Nodes::forecast,
                               &Nodes::noticeTitle, &Nodes::details, &Nodes::hint, &Nodes::message})
                if (!ui.add(node->name, Label{})) return false;
            for (auto* node : {&Nodes::back, &Nodes::next, &Nodes::remove, &Nodes::inspect, &Nodes::language, &Nodes::leave})
                if (!ui.add(node->name, Button{.normal=layout.color(*node)}, Label{})) return false;
            for (int i = 0; i < 3; ++i)
                if (!ui.add(choice(i), Button{.normal=(layout.button(Nodes::choice,false)<<8)|255,
                           .highlight=(layout.button(Nodes::choice,true)<<8)|255}, Label{})) return false;
            return ui.add("spiritBar", ProgressBar{}) && ui.add("prompt", Label{});
        });
    }
    bool shown(const Node& node) const {
        if (!widgets.observed()) return true;
        for (auto* parent = node.parent; parent; parent = parent->parent)
            if (!widgets.enabled(parent->name)) return false;
        return true;
    }
    Area place(const Node& node) {
        if (!shown(node)) return {};
        return widgets.place(node.name, layout.place(node));
    }
    Area paper(int count) {
        auto r = layout.place(Nodes::paper);
        int cut = Layout::compact ? 0 : layout.px((3 - count) * 49);
        r.y += cut / 2;
        r.h -= cut;
        return widgets.place(Nodes::paper.name, r);
    }
    Area inspect() { return place(Nodes::inspect); }
    Area sub(const Node& node, int n) {
        if (!shown(node)) return {};
        auto bounds = paper(n);
        if (bounds.w <= 0 || bounds.h <= 0) return {};
        return widgets.place(node.name, layout.place(node, &Nodes::paper, bounds));
    }
    Area row(int i, int n) {
        auto group = sub(Nodes::choices, n);
        if (group.w <= 0 || group.h <= 0) return {};
        return widgets.place(choice(i), layout.row(Nodes::choices, Nodes::choice, group, i, n));
    }
    Area action(int i) {
        return place(i == 0 ? Nodes::back : i == 1 ? Nodes::next : Nodes::remove);
    }
};
}
