#pragma once

#include "service/Service.hpp"
#include <Alpha/Engine/PanelCanvas.hpp>
#include "ConfessionPanel.hpp"
#include <stdio.h>

namespace Gameplay {
class ConfessionView {
    using Nodes = ConfessionPanel::Nodes;
    using Area = ConfessionPanel::Area;
    using Node = ConfessionPanel::Node;
    using Layout = ConfessionPanel::Layout;
    using Frame = Alpha::Engine::GameFrame;
    struct State {
        Phase phase;
        Visitor visitor;
        int round, position, focus;
        unsigned node, inspected, effects, nearby, history, lastEffect;
        float base;
        bool inside, ru, reachable, clean;
        bool operator==(const State&) const = default;
    };

    Alpha::Engine::UI::PanelCanvas canvas_;
    Alpha::Engine::UI::PanelCache<State, 320> cache_;
    static constexpr bool small = Layout::compact;
    static constexpr unsigned white = 0xeeeeee, gold = 0xe0c49b, muted = 0xbeb8b3, blue = 0xaac6da;

    bool ru_{};

    const char* tr(const char* key) const {
        if (ru_)
            for (auto& pair : Confessions::labels)
                if (std::string_view(pair[0]) == key) return pair[1];
        return key;
    }
    int px(int n) const { return panel.layout.px(n); }
    void box(Area r, const Node& node) {
        unsigned rgba = panel.layout.color(node);
        canvas_.box(r, rgba >> 8, rgba & 255);
    }
    void text(Area r, std::string_view value, int size = 17, unsigned color = white, int align = 1,
              bool bold = false) {
        canvas_.label(r, value, px(size), color, align, bold);
    }
    void button(Area r, const char* key, bool active) {
        canvas_.box(r, panel.layout.button(Nodes::choice, active));
        if (small && active) canvas_.box({r.x, r.y, 3, r.h}, gold);
        int gap = small ? 27 : px(std::string_view(key) == tr("Space") ? 90 : 46);
        int pad = px(small ? 10 : 17);
        text({r.x + pad, r.y, gap - pad, r.h}, small ? (active ? "X" : "-") : key, 18, active ? gold : muted);
    }
    void conversation(const Service& g) {
        bool result = g.phase == Phase::Result;
        int n = result ? 1 : int(g.story.choices());
        box(panel.paper(n), Nodes::paper);
        auto image = panel.sub(Nodes::portrait, n);
        box(image, Nodes::portrait);
        char line[320];
        auto title = tr(g.demon() ? "Demon" : "Parishioner");
        if (result) {
            snprintf(line, sizeof(line), "%s  %s%d", tr("Base spirit"), g.change > 0 ? "+" : "", int(g.change));
            title = line;
        }
        text(panel.sub(Nodes::speaker, n), title, 21, result && !g.succeeded ? 0xff8d76 : gold, 1, true);
        auto lang = panel.sub(Nodes::language, n);
        box(lang, Nodes::language);
        text(lang, small ? (ru_ ? "L1  EN" : "L1  RU") : (ru_ ? "EN" : "RU"), 15, muted, 2);
        text(panel.sub(Nodes::leave, n), small ? "O" : tr("E   Leave"), 16, muted, 2);
        if (result) {
            char trace[150]{};
            if (auto* f = g.spirit.find(g.leftBehind))
                snprintf(trace, sizeof(trace), "%s  %s%d", tr(f->name()), f->amount > 0 ? "+" : "",
                         int(f->amount));
            auto event = g.blessed     ? tr("The bells lift the spirit.")
                         : g.succeeded ? ""
                                       : tr("A shadow appeared at the altar.");
            snprintf(line, sizeof(line), "%s%s%s%s%s", tr(g.verdict()), *trace ? "\n" : "", trace,
                     *event ? "\n" : "", event);
        }
        text(panel.sub(Nodes::line, n), result ? line : g.story.text(), 22);
        auto h = panel.sub(Nodes::history, n);
        if (small && result) h.h = panel.row(0, 1).y - h.y - 8;
        box(h, Nodes::history);
        text(panel.sub(Nodes::historyTitle, n), tr("History"), 16, muted);
        if (g.history.empty())
            text(panel.sub(Nodes::emptyHistory, n), tr("No messages yet"), 16, 0x969195);
        int y = h.y + px(small ? 16 : 5);
        int height = (h.h - px(10)) / std::max(1, int(g.history.size()) * 2);
        auto turn = [&](const char* speaker, const char* value, unsigned color, int lines) {
            int margin = px(small ? 6 : 12), indent = small ? margin : px(167);
            int rowHeight = small ? lines * 12 : height;
            if (!small) text({h.x + margin, y, px(145), rowHeight}, speaker, 17, color);
            text({h.x + indent, y, h.w - indent - margin, rowHeight}, value, 17, small ? color : 0xc3c3c3);
            y += rowHeight;
        };
        int k = 0;
        for (const auto& [id, choice] : g.history) {
            const auto& old = g.story.lookup(id);
            turn(tr(g.demon() ? "Demon" : "Parishioner"), old.text[ru_], gold, k++ ? 2 : 3);
            turn(tr("You"), old.replies[choice].text[ru_], blue, 1);
        }
        for (int i = 0; i < n; ++i) {
            auto r = panel.row(i, n);
            bool active = result || i == panel.hover || i == panel.focus;
            char key[]{char('1' + i + 3 - n), 0};
            button(r, result ? tr("Space") : key, active);
            auto label = result ? tr(g.succeeded ? "Next visitor" : "Face the shadow")
                                : g.story.line().replies[i].text[ru_];
            int gap = small ? 27 : px(result ? 90 : 46);
            text({r.x + gap, r.y, r.w - gap - px(small ? 4 : 12), r.h}, label, 18, active ? white : muted);
        }
    }
    void hud(const Service& g, float base, bool reachable, unsigned nearby, bool clean) {
        auto p = panel.layout.place(Nodes::spirit), q = panel.layout.place(Nodes::service),
             inspect = panel.inspect();
        box(p, Nodes::spirit);
        box(q, Nodes::service);
        char line[240];
        int value = int(g.spirit.value(base) + .5f);
        text(panel.layout.place(Nodes::spiritTitle), tr("Church spirit"), 17, white, 1, true);
        snprintf(line, sizeof(line), "%d / 100", value);
        text(panel.layout.place(Nodes::spiritValue), line, 17, gold, 4);
        auto bar = panel.layout.place(Nodes::spiritBar);
        canvas_.box(bar, 0x454143);
        bar.w = bar.w * value / 100;
        canvas_.box(bar, value < 35 ? 0xd04c40 : gold);
        snprintf(line, sizeof(line), ru_ ? "Демонов далее  %d" : "Demons next  %d", g.forecast(base));
        text(panel.layout.place(Nodes::forecast), line, 15, muted);
        snprintf(line, sizeof(line), ru_ ? "Служба %d   Исповедь %d/%d" : "Service %d   Confession %d/%d",
                 g.round, g.position, g.config.visitors);
        text(panel.layout.place(Nodes::serviceTitle), line, 17, white, 2, true);
        box(inspect, Nodes::inspect);
        snprintf(line, sizeof(line), "%s   %s   %u", small ? "R1" : "F", tr("Spirit effects"),
                 unsigned(g.spirit.effects.size()));
        text(inspect, line, 16, muted, 2);
        if (g.inspected || g.inside) {
            auto r = panel.layout.place(Nodes::notice);
            box(r, Nodes::notice);
            auto* effect = g.spirit.find(g.inspected);
            bool intrusion = g.phase == Phase::Intrusion;
            text(panel.layout.place(Nodes::noticeTitle),
                 tr(effect      ? effect->name()
                    : intrusion ? "Intrusion"
                                : "Confessional"),
                 21, gold, 1, true);
            auto control = [&](int i, const char* compact, const char* wide) {
                auto a = panel.action(i);
                canvas_.box(a, 0x353537);
                text(a, small ? compact : tr(wide), 16, white, 2);
            };
            if (effect) {
                auto* site = effect->site < 0 ? nullptr : &g.sites[effect->site];
                snprintf(line, sizeof(line), "%s   %s%d%s    %s %d", tr(site ? site->name() : "Event"),
                         effect->amount < 0 ? "" : "+", effect->factor ? 15 : int(effect->amount),
                         effect->factor ? "%" : "", ru_ ? "Осталось" : "Remaining", effect->visits);
                text(panel.layout.place(Nodes::details), line, 18);
                text(panel.layout.place(Nodes::hint),
                     tr(!site   ? "Affects the whole church."
                        : clean ? "Remove it or leave it here."
                                : "Move closer and face the item to remove it."),
                     17, muted);
                control(0, ru_ ? "O  Назад" : "O  Back", "Esc    Back");
                if (g.spirit.effects.size() > 1)
                    control(1, ru_ ? "R1  Дальше" : "R1  Next", "F    Next effect");
                if (clean) control(2, ru_ ? "X  Убрать" : "X  Remove", "X    Remove");
            } else {
                text(panel.layout.place(Nodes::message),
                     tr(intrusion ? "A demon has slipped past the queue. Its whispers will weaken the church's "
                                    "spirit even after you banish it."
                                  : "Footsteps approach…"),
                     19);
                if (intrusion) control(0, ru_ ? "X  Изгнать" : "X  Banish", "Space    Banish the shadow");
            }
            return;
        }
        auto hint =
            nearby ? (small ? (ru_ ? "R1  Осмотреть" : "R1  Inspect") : (ru_ ? "F  Осмотреть" : "F  Inspect"))
            : reachable ? (small ? (ru_ ? "X  Войти в исповедальню" : "X  Enter the confessional")
                                 : tr("[E]  Enter the confessional"))
                        : tr("Approach the confessional by the far wall");
        auto v = panel.layout.area;
        int w = canvas_.width(hint, px(17)) + px(small ? 18 : 28);
        Area r{v.x + (v.w - w) / 2, v.y + v.h - px(small ? 32 : 62), w, px(small ? 19 : 40)};
        canvas_.box(r, 0x141316, 215);
        text(r, hint, 17, white, 2);
    }

  public:
    ConfessionPanel panel;
    bool load() {
        static constexpr unsigned char glyphs[]{
#embed "../../assets/ui/Glyphs.bin"
        };
        static constexpr unsigned char metrics[]{
#embed "../../assets/ui/LiberationSans.fnt"
        };
        return panel.layout.load() &&
               canvas_.load("ui/LiberationSans.fnt", {reinterpret_cast<const char*>(metrics), sizeof(metrics)},
                            glyphs);
    }
    bool draw(Frame& frame, const Service& g, float base, bool reachable, unsigned nearby, bool clean,
              auto portrait) {
        ru_ = g.story.secondLanguage();
        if (!canvas_.begin(frame, panel.layout.area)) return false;
        State state{g.phase,         g.visitor,
                    g.round,         g.position,
                    panel.focus,     g.story.id(),
                    g.inspected,     unsigned(g.spirit.effects.size()),
                    nearby,          g.history.size(),
                    g.spirit.serial, base,
                    g.inside,        ru_,
                    reachable,       clean};
        if (!cache_.draw(frame, state, [&] {
                if (g.talking())
                    conversation(g);
                else
                    hud(g, base, reachable, nearby, clean);
                return canvas_.ok();
            }))
            return false;
        if (!g.talking()) return true;
        int count = g.phase == Phase::Result ? 1 : int(g.story.choices());
        return portrait(panel.sub(Nodes::portrait, count), g.demon() ? 0xff5745 : 0xffffff);
    }
};
}
