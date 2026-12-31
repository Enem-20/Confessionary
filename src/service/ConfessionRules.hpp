#pragma once

#include "components/Service.hpp"
#include <Alpha/Engine/GameList.hpp>
#include <algorithm>

namespace Gameplay {
enum class Visitor { Parishioner, Penitent, Impostor, Apparition };
enum class Phase { Arriving, Listening, Result, Intrusion, Departing };

enum class Verdict { Banished, Deceived, DrivenAway, Repented, Forgiven };

struct Outcome {
    float faith;
    int streak;
    bool succeeded, blessed;
};

inline Outcome resolveChoice(bool banish, bool disguised, float faith, int streak, const Components::Service& rules) {
    const bool success = banish == disguised;
    const int count = success ? streak + 1 : 0;
    const bool blessing = count >= std::max(1, rules.streak);
    return {std::clamp(faith + (success ? rules.reward : -rules.penalty), 0.f, 100.f),
            blessing ? 0 : count, success, blessing};
}

class VisitorQueue {
    Alpha::Engine::GameList<Visitor, 1024> entries_;
public:
    int size() const { return int(entries_.size()); }
    Visitor at(int index) const { return entries_[index]; }
    void prepare(int count, int demons, auto&& random) {
        entries_.resize(count);
        std::fill(entries_.begin(), entries_.end(), Visitor::Parishioner);
        int first = random(2);
        for (int i = 0; i < demons; ++i)
            entries_[i] = (i + first) % 2 ? Visitor::Penitent : Visitor::Impostor;
        for (int i = count - 1; i > 0; --i)
            std::swap(entries_[i], entries_[random(i + 1)]);
    }
};
}
