#pragma once

#include "components/Spirituality.hpp"
#include "confession/ConfessionController.hpp"
#include "confession/ConfessionView.hpp"

namespace Editor {
class PanelPreview {
    Gameplay::ConfessionView view_;
    Gameplay::Service service_;
    Gameplay::Components::Spirituality faith_;
    unsigned entry_{};
    bool initialized_{};

    void reset(bool inside) {
        bool second = service_.story.secondLanguage();
        service_ = {};
        faith_ = {};
        service_.start({}, faith_, 1);
        service_.visitor = Gameplay::Visitor::Parishioner;
        service_.tick(Gameplay::Service::arrival, faith_.value);
        service_.story.start(Gameplay::Confessions::roots[entry_]);
        if (second) service_.switchLanguage();
        service_.inside = inside;
        view_.panel.focus = 0;
        view_.panel.hover = -1;
    }

  public:
    static void statesFor(auto& context) {
        const auto& key = context.focus;
        for (auto& item : context.descriptions) {
            if (item.name != key) continue;
            if (item.state == "Talk") context.states = {"Talk", "Result"};
            else if (item.state == "HUD") context.states = {"HUD", "Notice", "Effects", "Intrusion"};
            else if (key == "message") context.states = {"Notice", "Intrusion"};
            else if (item.state == "Notice") context.states = {"Notice", "Effects", "Intrusion"};
            else if (key == "back") context.states = {"Effects", "Intrusion"};
            else context.states = {item.state};
            return;
        }
    }
    static void describe(auto& context) {
        context.states = {"Talk", "HUD", "Notice", "Effects", "Intrusion", "Result"};
        auto add = [&](const char* state, const char* role, std::initializer_list<const char*> names) {
            for (auto name : names) context.descriptions.push_back({name, role, state});
        };
        add("Talk", "Panel", {"paper", "choices", "history"});
        add("Talk", "Image", {"portrait"});
        add("Talk", "Label", {"speaker", "line", "historyTitle", "emptyHistory"});
        add("Talk", "Button", {"choice", "language", "leave"});
        add("HUD", "Panel", {"spirit", "service"});
        add("HUD", "ProgressBar", {"spiritBar"});
        add("HUD", "Label", {"spiritTitle", "spiritValue", "forecast", "serviceTitle"});
        add("HUD", "Button", {"inspect"});
        add("Notice", "Panel", {"notice"});
        add("Notice", "Label", {"noticeTitle", "message"});
        add("Effects", "Label", {"details", "hint"});
        add("Effects", "Button", {"back", "next", "remove"});
    }
    std::string_view state() const {
        if (service_.inspected) return "Effects";
        if (!service_.inside) return "HUD";
        if (service_.phase == Gameplay::Phase::Intrusion) return "Intrusion";
        if (service_.phase == Gameplay::Phase::Result) return "Result";
        return service_.talking() ? "Talk" : "Notice";
    }
    void activate(std::string_view mode) {
        reset(mode != "HUD");
        if (mode == "Notice") service_.phase = Gameplay::Phase::Arriving;
        if (mode == "Intrusion") service_.phase = Gameplay::Phase::Intrusion;
        if (mode == "Result") {
            service_.phase = Gameplay::Phase::Result;
            service_.succeeded = true;
        }
        if (mode == "Effects") {
            service_.inspected = service_.spirit.add({.kind = 0, .visits = 3, .amount = 5});
            service_.spirit.add({.kind = 1, .visits = 2, .amount = -3});
        }
    }
    static constexpr auto path = "ui/Confession.ui.json";
    bool load(std::string_view source) {
        if (!initialized_) {
            if (!view_.load()) return false;
            reset(true);
            initialized_ = true;
        }
        return view_.panel.layout.load(source);
    }
    void toolbar(Surface& ui, Box area) {
        if (ui.button({area.x, area.y, 56, 22}, service_.inside ? "HUD" : "Talk"))
            service_.toggle(true);
        if (ui.button({area.x + 58, area.y, 60, 22}, "Reset")) reset(true);
        if (ui.button({area.x + 120, area.y, 60, 22}, "Next")) {
            entry_ = (entry_ + 1) % std::size(Gameplay::Confessions::roots);
            reset(true);
        }
    }
    bool draw(Surface& ui, Runtime& runtime, Box view) {
        UI::WidgetArea area{view.x, view.y, view.w, view.h};
        UI::DialogueInput input;
        input.x = ui.mouse.x;
        input.y = ui.mouse.y;
        input.click = ui.click(view);
        input.hover = ui.hover(view);
        Gameplay::ConfessionController::update(view_.panel, service_, faith_, area, input, true, 0, service_.inspected != 0);
        if (service_.phase == Gameplay::Phase::Departing) {
            entry_ = (entry_ + 1) % std::size(Gameplay::Confessions::roots);
            reset(true);
        }
        return view_.draw(runtime.draw(), service_, faith_.value, true, 0, service_.inspected != 0,
                          [&](UI::WidgetArea rect, unsigned tint) {
            static const UI::BitmapFont empty;
            UI::WidgetCanvas canvas(runtime.draw(), area, empty);
            Material portrait;
            portrait.source = "materials/walk_right.mat";
            canvas.sprite(rect, tint, &portrait, 2.f + 3.f / 26, 1.f / 36, 20.f / 26, 18.f / 36);
            return canvas.ok;
        });
    }
};
}
