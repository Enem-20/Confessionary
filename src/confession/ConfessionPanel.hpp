#pragma once

#include <Alpha/Engine/PanelLayout.hpp>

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
    int focus{}, hover{-1};

    Area paper(int count) const {
        auto r = layout.place(Nodes::paper);
        int cut = Layout::compact ? 0 : layout.px((3 - count) * 49);
        r.y += cut / 2;
        r.h -= cut;
        return r;
    }
    Area inspect() const { return layout.place(Nodes::inspect); }
    Area sub(const Node& node, int n) const {
        if constexpr (Layout::compact) return layout.place(node);
        return layout.place(node, &Nodes::paper, paper(n));
    }
    Area row(int i, int n) const {
        return layout.row(Nodes::choices, Nodes::choice, sub(Nodes::choices, n), i, n);
    }
    Area action(int i) const {
        return layout.place(i == 0   ? Nodes::back
                            : i == 1 ? Nodes::next
                                     : Nodes::remove);
    }
};
}
