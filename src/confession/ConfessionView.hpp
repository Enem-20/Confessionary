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
        int round, position, focus, hover, roundSize;
        unsigned node, inspected, effects, nearby, history;
        bool inside, ru, reachable, clean, succeeded, blessed;
        int x, y, width, height;
        int spirit{}, forecast{}, kind{-1}, site{-1}, visits{};
        float change{}, amount{};
        bool factor{};
        std::array<Confessions::Turn, 3> replies{};
        bool operator==(const State&) const = default;
    };

    static const char* findingName(int kind) {
        static constexpr const char* names[]{
            "Pilgrim's candles", "Cursed candles", "Blessed chalice", "Desecrated chalice",
            "Mark of the three candles", "Inverted mark", "Church bells", "Whispers"};
        return names[std::clamp(kind, 0, 7)];
    }
    static const char* siteName(int kind) {
        static constexpr const char* names[]{"By the confessional", "On a pew", "Behind a pillar", "On the wall"};
        return names[std::clamp(kind, 0, 3)];
    }
    static const char* verdictText(Verdict verdict) {
        switch (verdict) {
        case Verdict::Banished: return "The impostor was banished.";
        case Verdict::Deceived: return "The demon deceived you.";
        case Verdict::DrivenAway: return "You drove away a penitent.";
        case Verdict::Repented: return "The demon repented.";
        case Verdict::Forgiven: return "The sins were forgiven.";
        }
        return "";
    }

    Alpha::Engine::UI::PanelCanvas canvas_;
    Alpha::Engine::UI::PanelCache<State, 320> cache_;
    static constexpr bool small = Layout::compact;
    static constexpr unsigned white = 0xeeeeee, gold = 0xe0c49b, muted = 0xbeb8b3, blue = 0xaac6da;

    bool ru_{};
    Area portrait_{};

    const char* tr(const char* key) const {
        if (ru_)
            for (auto& pair : Confessions::labels)
                if (std::string_view(pair[0]) == key) return pair[1];
        return key;
    }
    int px(int n) const { return panel.layout.px(n); }
    void box(Area r, const Node& node) {
        unsigned rgba = panel.layout.color(node);
        if (auto* object = panel.widgets.find(node.name)) {
            if (auto* group = object->getComponent<Alpha::Engine::UI::Group>()) rgba = group->background;
            if (auto* button = object->getComponent<Alpha::Engine::UI::Button>()) rgba = button->normal;
        }
        canvas_.box(r, rgba >> 8, rgba & 255);
    }
    void text(Area r, std::string_view value, int size = 17, unsigned color = white, int align = 1,
              bool bold = false) {
        canvas_.label(r, value, px(size), color, align, bold);
    }
    void caption(const char* key, Area r, std::string_view value, int size, unsigned color = white,
                 int align = 1, bool bold = false) {
        auto label = panel.widgets.caption(key, value, (color << 8) | 255, float(size));
        if (label.color & 255)
            text(r, label.text, int(std::clamp(label.size, 1.f, 512.f)), label.color >> 8, align, bold);
    }
    void button(Area r, int index, const char* key, bool active) {
        auto color = panel.layout.button(Nodes::choice, active);
        if (auto* object = panel.widgets.find(panel.choice(index))) {
            if (auto* item = object->getComponent<Alpha::Engine::UI::Button>()) {
                item->focused = active;
                item->hovered = index == panel.hover;
                color = (!item->interactable ? item->disabled : active ? item->highlight : item->normal) >> 8;
            }
        }
        if (r.w <= 0 || r.h <= 0) return;
        canvas_.box(r, color);
        if (small && active) canvas_.box({r.x, r.y, 3, r.h}, gold);
        int gap = small ? 27 : px(std::string_view(key) == tr("Space") ? 90 : 46);
        int pad = px(small ? 10 : 17);
        text({r.x + pad, r.y, gap - pad, r.h}, small ? (active ? "X" : "-") : key, 18, active ? gold : muted);
    }
    void conversation(const Service& g) {
        bool result = g.phase == Phase::Result;
        int n = result ? 1 : int(g.story.choices());
        box(panel.paper(n), Nodes::paper);
        portrait_ = panel.sub(Nodes::portrait, n);
        box(portrait_, Nodes::portrait);
        char line[320];
        auto title = tr(g.demon() ? "Demon" : "Parishioner");
        if (result) {
            snprintf(line, sizeof(line), "%s  %s%d", tr("Base spirit"), g.change > 0 ? "+" : "", int(g.change));
            title = line;
        }
        caption("speaker", panel.sub(Nodes::speaker, n), title, 21, result && !g.succeeded ? 0xff8d76 : gold, 1, true);
        auto lang = panel.sub(Nodes::language, n);
        box(lang, Nodes::language);
        caption("language", lang, small ? (ru_ ? "L1  EN" : "L1  RU") : (ru_ ? "EN" : "RU"), 15, muted, 2);
        caption("leave", panel.sub(Nodes::leave, n), small ? "O" : tr("E   Leave"), 16, muted, 2);
        if (result) {
            char trace[150]{};
            if (auto* f = g.spirit.find(g.leftBehind))
                snprintf(trace, sizeof(trace), "%s  %s%d", tr(findingName(f->kind)), f->amount > 0 ? "+" : "",
                         int(f->amount));
            auto event = g.blessed     ? tr("The bells lift the spirit.")
                         : g.succeeded ? ""
                                       : tr("A shadow appeared at the altar.");
            snprintf(line, sizeof(line), "%s%s%s%s%s", tr(verdictText(g.verdict())), *trace ? "\n" : "", trace,
                     *event ? "\n" : "", event);
        }
        caption("line", panel.sub(Nodes::line, n), result ? line : g.story.text(), 22);
        auto h = panel.sub(Nodes::history, n);
        if (small && result && h.w > 0) h.h = panel.row(0, 1).y - h.y - 8;
        box(h, Nodes::history);
        caption("historyTitle", panel.sub(Nodes::historyTitle, n), tr("History"), 16, muted);
        if (g.history.empty() && h.w > 0)
            caption("emptyHistory", panel.sub(Nodes::emptyHistory, n), tr("No messages yet"), 16, 0x969195);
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
            if (h.w <= 0 || h.h <= 0) break;
            const auto& old = g.story.lookup(id);
            turn(tr(g.demon() ? "Demon" : "Parishioner"), old.text[ru_], gold, k++ ? 2 : 3);
            turn(tr("You"), old.replies[choice].text[ru_], blue, 1);
        }
        for (int i = 0; i < n; ++i) {
            auto r = panel.row(i, n);
            bool active = result || i == panel.hover || i == panel.focus;
            char key[]{char('1' + i + 3 - n), 0};
            button(r, i, result ? tr("Space") : key, active);
            auto label = result ? tr(g.succeeded ? "Next visitor" : "Face the shadow")
                                : g.story.line().replies[i].text[ru_];
            int gap = small ? 27 : px(result ? 90 : 46);
            caption(panel.choice(i), {r.x + gap, r.y, r.w - gap - px(small ? 4 : 12), r.h}, label, 18, active ? white : muted);
        }
    }
    void hud(const Service& g, const State& state) {
        const auto reachable = state.reachable, clean = state.clean;
        const auto nearby = state.nearby;
        auto p = panel.place(Nodes::spirit), q = panel.place(Nodes::service),
             inspect = panel.inspect();
        box(p, Nodes::spirit);
        box(q, Nodes::service);
        char line[240];
        int value = state.spirit;
        caption("spiritTitle", panel.place(Nodes::spiritTitle), tr("Church spirit"), 17, white, 1, true);
        snprintf(line, sizeof(line), "%d / 100", value);
        caption("spiritValue", panel.place(Nodes::spiritValue), line, 17, gold, 4);
        auto bar = panel.place(Nodes::spiritBar);
        auto progress = panel.widgets.progress("spiritBar", {float(value) / 100.f, 0x454143ff,
                                              ((value < 35 ? 0xd04c40u : gold) << 8) | 255});
        canvas_.box(bar, progress.track >> 8);
        bar.w = int(bar.w * std::clamp(progress.value, 0.f, 1.f) + .0001f);
        canvas_.box(bar, progress.fill >> 8);
        snprintf(line, sizeof(line), ru_ ? "Демонов далее  %d" : "Demons next  %d", state.forecast);
        caption("forecast", panel.place(Nodes::forecast), line, 15, muted);
        snprintf(line, sizeof(line), ru_ ? "Служба %d   Исповедь %d/%d" : "Service %d   Confession %d/%d",
                 g.round, g.position, g.roundSize());
        caption("serviceTitle", panel.place(Nodes::serviceTitle), line, 17, white, 2, true);
        box(inspect, Nodes::inspect);
        snprintf(line, sizeof(line), "%s   %s   %u", small ? "R1" : "F", tr("Spirit effects"),
                 unsigned(g.spirit.effects.size()));
        caption("inspect", inspect, line, 16, muted, 2);
        if (g.inspected || g.inside) {
            auto r = panel.place(Nodes::notice);
            box(r, Nodes::notice);
            auto* effect = g.spirit.find(g.inspected);
            bool intrusion = g.phase == Phase::Intrusion;
            caption("noticeTitle", panel.place(Nodes::noticeTitle),
                 tr(effect      ? findingName(effect->kind)
                    : intrusion ? "Intrusion"
                                : "Confessional"),
                 21, gold, 1, true);
            auto control = [&](int i, const char* compact, const char* wide) {
                auto a = panel.action(i);
                auto* item = panel.widgets.button(i == 0 ? "back" : i == 1 ? "next" : "remove");
                canvas_.box(a, item && item->normal != 0xffffffff ? item->normal >> 8 : 0x353537);
                caption(i == 0 ? "back" : i == 1 ? "next" : "remove", a, small ? compact : tr(wide), 16, white, 2);
            };
            if (effect) {
                auto* site = effect->site < 0 ? nullptr : &g.sites[effect->site];
                snprintf(line, sizeof(line), "%s   %s%d%s    %s %d", tr(site ? siteName(site->kind) : "Event"),
                         effect->amount < 0 ? "" : "+", effect->factor ? 15 : int(effect->amount),
                         effect->factor ? "%" : "", ru_ ? "Осталось" : "Remaining", effect->visits);
                caption("details", panel.place(Nodes::details), line, 18);
                caption("hint", panel.place(Nodes::hint),
                     tr(!site   ? "Affects the whole church."
                        : clean ? "Remove it or leave it here."
                                : "Move closer and face the item to remove it."),
                     17, muted);
                control(0, ru_ ? "O  Назад" : "O  Back", "Esc    Back");
                if (g.spirit.effects.size() > 1)
                    control(1, ru_ ? "R1  Дальше" : "R1  Next", "F    Next effect");
                if (clean) control(2, ru_ ? "X  Убрать" : "X  Remove", "X    Remove");
            } else {
                caption("message", panel.place(Nodes::message),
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
        r = panel.widgets.place("prompt", r);
        canvas_.box(r, 0x141316, 215);
        caption("prompt", r, hint, 17, white, 2);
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
        if (!panel.widgets.visible()) return true;
        ru_ = g.story.secondLanguage();
        if (!canvas_.begin(frame, panel.layout.area)) return false;
        const auto area = panel.layout.area;
        State state{g.phase, g.visitor, g.round, g.position, panel.focus, panel.hover, g.roundSize(),
                    g.story.id(), g.inspected, unsigned(g.spirit.effects.size()), nearby, unsigned(g.history.size()),
                    g.inside, ru_, reachable, clean, g.succeeded, g.blessed, area.x, area.y, area.w, area.h};
        const bool talking = g.talking();
        if (!talking) {
            const float spirit = g.spirit.value(base);
            state.spirit = int(spirit + .5f);
            state.forecast = g.forecastForSpirit(spirit);
        }
#if ALPHA_PS1
        if (talking) {
            state.change = g.change;
            std::copy(g.history.begin(), g.history.end(), state.replies.begin());
        }
        if (const auto* effect = g.spirit.find(talking ? g.leftBehind : g.inspected)) {
            state.kind = effect->kind;
            state.amount = effect->amount;
            state.visits = effect->visits;
            state.factor = effect->factor;
            if (effect->site >= 0) state.site = std::clamp(g.sites[effect->site].kind, 0, 3);
        }
#endif
        if (!cache_.draw(frame, state, [&] {
                if (talking)
                    conversation(g);
                else
                    hud(g, state);
                return canvas_.ok();
            }, !panel.widgets.observed()))
            return false;
        if (!talking) return true;
        auto image = portrait_;
        return image.w < 1 || image.h < 1 || portrait(image, g.demon() ? 0xff5745 : 0xffffff);
    }
};
}
