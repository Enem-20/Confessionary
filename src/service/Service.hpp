#pragma once

#include "components/Service.hpp"
#include "components/Spirituality.hpp"
#include <Alpha/Engine/FixedDialogue.hpp>
#include <Alpha/Engine/GameList.hpp>
#include <Alpha/Engine/Point2D.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace Gameplay {
namespace Confessions {
#include <Story.inc>
template <class T, unsigned N> using List = Alpha::Engine::GameList<T, N>;
using Turn = std::pair<unsigned, int>;
}

enum class Visitor { Parishioner, Penitent, Impostor, Apparition };
enum class Phase { Arriving, Listening, Result, Intrusion, Departing };

struct Finding {
    unsigned id{};
    int kind{}, site{-1}, visits{};
    float amount{};
    bool factor{};
    static constexpr const char* names[]{
        "Pilgrim's candles",         "Cursed candles", "Blessed chalice", "Desecrated chalice",
        "Mark of the three candles", "Inverted mark",  "Church bells",    "Whispers"};
    const char* name() const { return names[kind]; }
};

struct Place {
    Alpha::Engine::Point2D position;
    int kind{};
    bool wall{};
    unsigned object{~0u};
    static constexpr const char* names[]{"By the confessional", "On a pew", "Behind a pillar", "On the wall"};
    const char* name() const { return names[std::clamp(kind, 0, 3)]; }
};

struct Spirit {
    Confessions::List<Finding, 12> effects;
    unsigned serial{};

    float value(float base) const {
        float sum = base, scale = 1;
        for (auto& m : effects) {
            if (m.factor)
                scale *= m.amount;
            else
                sum += m.amount;
        }
        return std::clamp(sum * scale, 0.f, 100.f);
    }
    unsigned add(Finding finding) {
        finding.id = serial + 1;
        if (!finding.id || !effects.try_push_back(finding)) return 0;
        return serial = finding.id;
    }
    const Finding* find(unsigned id) const {
        if (!id) return nullptr;
        auto it = std::ranges::find(effects, id, &Finding::id);
        return it == effects.end() ? nullptr : &*it;
    }
    void removeIf(auto predicate) {
        unsigned keep = 0;
        for (auto& item : effects)
            if (!predicate(item)) effects[keep++] = item;
        effects.resize(keep);
    }
    void expire() {
        removeIf([](Finding& f) { return f.visits > 0 && --f.visits == 0; });
    }
};

class Service {
    unsigned state_{};
    unsigned next() {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 17;
        return state_ ^= state_ << 5;
    }
    int random(int n) { return int((std::uint64_t(next()) * n) >> 32); }
    float chance() { return float(next() >> 8) / 16777216; }
    Confessions::List<Visitor, 1024> queue_;
    int consecutive_{};
    void call(bool intrusion, float base) {
        if (!intrusion) {
            if (position == int(queue_.size())) {
                ++round;
                position = 0;
                int demons = forecast(base);
                queue_.resize(config.visitors);
                std::fill(queue_.begin(), queue_.end(), Visitor::Parishioner);
                int first = random(2);
                for (int i = 0; i < demons; ++i)
                    queue_[i] = (i + first) % 2 ? Visitor::Penitent : Visitor::Impostor;
                for (int i = config.visitors - 1; i > 0; --i)
                    std::swap(queue_[i], queue_[random(i + 1)]);
            }
            visitor = queue_[position++];
        } else
            visitor = Visitor::Apparition;
        phase = Phase::Arriving;
        elapsed = 0;
        leftBehind = 0;
        blessed = false;
    }
    void leaveTrace() {
        if (chance() >= config.chance) return;
        int chosen = -1, free = 0;
        for (int i = 0; i < int(sites.size()); ++i)
            if (std::ranges::find(spirit.effects, i, &Finding::site) == spirit.effects.end() && !random(++free))
                chosen = i;
        if (chosen < 0) return;
        int kind = sites[chosen].wall ? 4 + random(2) : random(4);
        leftBehind = spirit.add({0, kind, chosen, 3, kind % 2 ? -5.f : 5.f});
    }

  public:
    Components::Service config;
    Spirit spirit;
    Confessions::List<Place, 32> sites;
    Alpha::Engine::FixedDialogue story{Confessions::lines, Confessions::roots};
    Confessions::List<Confessions::Turn, 3> history;
    Visitor visitor{};
    Phase phase{};
    int position{}, round{};
    unsigned leftBehind{}, inspected{};
    bool inside{}, succeeded{}, blessed{};
    float change{}, elapsed{};
    static constexpr float arrival = 1.8f, departure = .35f;

    int roundSize() const { return int(queue_.size()); }
    void configure(const Components::Service& settings) {
        config = settings;
        config.visitors = std::clamp(config.visitors, 1, 1024);
    }
    bool start(Components::Service settings, Components::Spirituality& faith, unsigned seed) {
        configure(settings);
        faith.value = std::clamp(faith.value, 0.f, 100.f);
        state_ = seed ? seed : 1;
        call(false, faith.value);
        return true;
    }
    int forecast(float base) const {
        int lo = std::clamp(config.minimum, 0, config.visitors);
        int hi = std::clamp(config.maximum, lo, config.visitors);
        float value = hi + (lo - hi) * (spirit.value(base) * .01f);
        int whole = int(value);
        float fraction = value - whole;
        return whole + (fraction > .5f || (fraction == .5f && (whole & 1)));
    }
    bool demon() const {
        return visitor == Visitor::Penitent || visitor == Visitor::Apparition ||
               (visitor == Visitor::Impostor && (phase == Phase::Result || phase == Phase::Departing));
    }
    const char* verdict() const {
        if (visitor == Visitor::Impostor)
            return succeeded ? "The impostor was banished." : "The demon deceived you.";
        if (!succeeded) return "You drove away a penitent.";
        return demon() ? "The demon repented." : "The sins were forgiven.";
    }
    bool talking() const {
        return inside && !inspected && (phase == Phase::Listening || phase == Phase::Result);
    }
    void tick(float dt, float base) {
        elapsed += dt;
        if (phase == Phase::Departing && elapsed >= departure)
            call(visitor != Visitor::Apparition && !succeeded, base);
        if (phase != Phase::Arriving || elapsed < arrival) return;
        if (visitor == Visitor::Apparition) {
            phase = Phase::Intrusion;
            spirit.add({0, 7, -1, 3, -10});
        } else {
            phase = Phase::Listening;
            history.clear();
            auto roots = story.entries();
            story.start(roots[random(int(roots.size()))]);
        }
    }
    void toggle(bool reachable) {
        if (!inside && !reachable) return;
        inside = !inside;
        inspected = 0;
    }
    void choose(int index, Components::Spirituality& faith) {
        if (!talking() || phase != Phase::Listening || index < 0 || index >= int(story.choices())) return;
        if (history.size() == history.max_size()) {
            std::move(history.begin() + 1, history.end(), history.begin());
            history.resize(history.size() - 1);
        }
        history.emplace_back(story.id(), index);
        story.select(index);
        bool disguised = visitor == Visitor::Impostor;
        auto action = story.advance(disguised);
        if (action.empty()) return;
        phase = Phase::Result;
        succeeded = (action == "banish") == disguised;
        consecutive_ = succeeded ? consecutive_ + 1 : 0;
        spirit.expire();
        auto old = faith.value;
        faith.value = std::clamp(old + (succeeded ? config.reward : -config.penalty), 0.f, 100.f);
        change = faith.value - old;
        blessed = consecutive_ >= std::max(1, config.streak);
        if (blessed) {
            consecutive_ = 0;
            blessed = spirit.add({0, 6, -1, 4, 1.15f, true}) != 0;
        }
        leaveTrace();
    }
    void proceed() {
        if (!inside || inspected || (phase != Phase::Result && phase != Phase::Intrusion)) return;
        phase = Phase::Departing;
        elapsed = 0;
    }
    void dismiss() { inspected = 0; }
    void switchLanguage() { story.switchLanguage(); }
    void inspect(unsigned nearby) {
        auto& list = spirit.effects;
        if (list.empty()) return;
        if (!inspected && spirit.find(nearby))
            inspected = nearby;
        else {
            auto it = std::ranges::find(list, inspected, &Finding::id);
            inspected = (it == list.end() || ++it == list.end() ? list.front() : *it).id;
        }
    }
    void clean(bool reachable) {
        auto* selected = spirit.find(inspected);
        if (inside || !selected || selected->site < 0 || !reachable) return;
        spirit.removeIf([&](auto& item) { return item.id == inspected; });
        inspected = 0;
    }
};
}
