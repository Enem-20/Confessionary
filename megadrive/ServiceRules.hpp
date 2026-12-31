#pragma once

#include "ChurchFont.hpp"

namespace Church {
namespace MD = Alpha::Engine::MegaDrive;
using MD::Byte;
enum class Cue : Byte { None, Select, Success, Failure, Bells, Intrusion, Clean };
enum class Phase : Byte { Arriving, Listening, Result, Intrusion, Departing };
enum class Visitor : Byte { Parishioner, Penitent, Impostor, Apparition };
enum class Action : Byte { ask, forgive, banish };

namespace Data {
struct Rules { int faith, visitors, minimum, maximum, reward, penalty, streak, chance, reach; };
struct Site { short x, y; int kind; bool wall; };
struct Booth { short x, y, halfWidth, halfHeight, reach; };
consteval int pixel(double n) { return int(n < 0 ? n - .5 : n + .5); }

// Wrap dialogue and map UTF-32 to the resident tile font at compile time.
// Overflow is a build error, preventing choices disappearing off screen.
template<unsigned Columns, unsigned Rows>
struct Copy {
    Byte cells[Rows][Columns]{};
    constexpr Copy() = default;
    consteval Copy(const char32_t* s) {
        unsigned x = 0, y = 0;
        while (*s) {
            if (*s == U' ') {
                ++s;
                continue;
            }
            const auto* end = s;
            while (*end && *end != U' ') ++end;
            if (x && x + 1 + (end-s) > Columns) { x = 0; ++y; }
            else if (x) ++x;
            while (s < end) cells[y][x++] = Font::glyph(*s++);
        }
    }
};
struct Reply { Copy<32,2> text[2]; Action action; Byte real{}, fake{}; };
struct Node { Copy<34,4> line[2]; Byte count; Reply options[3]; };

#include <ServiceData.hpp>

inline constexpr int siteCount = sizeof sites / sizeof(Site);
static_assert(rules.visitors >= 1 && rules.visitors <= 255 && rules.streak > 0 &&
              rules.minimum >= 0 && rules.minimum <= rules.maximum && rules.maximum <= rules.visitors &&
              rules.chance >= 0 && rules.chance <= 100 && rules.faith >= 0 && rules.faith <= 100);
static_assert(siteCount > 0 && siteCount <= 32);
static_assert([] { for (auto site : sites) if (site.kind < 0 || site.kind > 3) return false; return true; }());

constexpr int clamp(int n) { return n < 0 ? 0 : n > 100 ? 100 : n; }
constexpr int forecast(int spirit) {
    const int n = rules.maximum * 100 - (rules.maximum - rules.minimum) * spirit;
    return (n + 49 + ((n / 100) & 1)) / 100; // nearest, ties to even
}
struct SpiritTable {
    Byte visitors[101]{}, blessing[101]{};
    consteval SpiritTable() {
        for (int i = 0; i <= 100; ++i) {
            visitors[i] = Byte(forecast(i));
            blessing[i] = Byte(clamp((i * 115 + 50) / 100));
        }
    }
};
inline constexpr SpiritTable spiritTable{};
constexpr int gap(int offset, int half) {
    const int d = (offset < 0 ? -offset : offset) - half;
    return d > 0 ? d : 0;
}
constexpr int squared(short x, short y) { return x*x + y*y; }
constexpr bool reachable(int x, int y) {
    return squared(gap(x - booth.x, booth.halfWidth), gap(y - booth.y, booth.halfHeight))
        <= booth.reach * booth.reach;
}
}

struct Finding {
    int site;
    Byte kind, visits;
    int amount() const { return kind == 7 ? -10 : kind & 1 ? -5 : 5; }
};

// Fixed storage for the cartridge. Only duration transitions and button edges
// change the panel. Nothing allocates or uses soft floating point on the 68000.
struct Session {
    Visitor queue[Data::rules.visitors]{}, visitor{};
    Phase phase{};
    unsigned short timer{}, round{}, randomState{0x9547};
    int faith{Data::rules.faith}, delta{}, streak{}, spirit{faith};
    Byte position{Data::rules.visitors}, node{}, focus{}, count{}, inspect{}, trace{};
    static constexpr unsigned capacity = 12;
    Finding effects[capacity]{};
    bool pal{}, inside{}, near{}, canClean{}, success{}, bells{}, ru{true}, dirty{true};

    unsigned random(unsigned short limit) {
        randomState = randomState * 25173u + 13849u;
        return (unsigned(randomState) * limit) >> 16;
    }
    void refreshSpirit() {
        int sum = faith;
        unsigned blessings{};
        for (unsigned i = 0; i < count; ++i) {
            if (effects[i].kind == 6) ++blessings;
            else sum += effects[i].amount();
        }
        spirit = Data::clamp(sum);
        while (blessings) {
            spirit = Data::spiritTable.blessing[spirit];
            --blessings;
        }
    }
    void arrive(bool intrusion) {
        if (intrusion) visitor = Visitor::Apparition;
        else {
            if (position == Data::rules.visitors) {
                ++round;
                position = 0;
                int demons = Data::spiritTable.visitors[spirit];
                unsigned first = random(2);
                for (int i = 0; i < Data::rules.visitors; ++i)
                    queue[i] = i >= demons ? Visitor::Parishioner :
                        (i + first) & 1 ? Visitor::Penitent : Visitor::Impostor;
                for (int i = Data::rules.visitors - 1; i > 0; --i) {
                    int j = random(i+1);
                    auto t = queue[i];
                    queue[i] = queue[j];
                    queue[j] = t;
                }
            }
            visitor = queue[position++];
        }
        phase = Phase::Arriving;
        timer = pal ? 90 : 108;
        focus = trace = 0;
        dirty = true;
    }
    void leaveTrace() {
        if (count == capacity || random(100) >= Data::rules.chance) return;
        int site = -1, available = 0;
        for (int i = 0; i < Data::siteCount; ++i) {
            bool taken = false;
            for (unsigned j = 0; j < count; ++j) taken |= effects[j].site == i;
            if (!taken && !random(++available)) site = i;
        }
        if (site < 0) return;
        effects[count++] = {site, Byte(Data::sites[site].wall ? 4 + random(2) : random(4)), 3};
        trace = count;
    }
    Cue choose() {
        const auto& choice = Data::story[node].options[focus];
        focus = 0;
        const bool disguised = visitor == Visitor::Impostor;
        if (choice.action == Action::ask) {
            node = disguised ? choice.fake : choice.real;
            return Cue::Select;
        }
        phase = Phase::Result;
        success = (choice.action == Action::banish) == disguised;
        const int before = faith;
        faith = Data::clamp(faith + (success ? Data::rules.reward : -Data::rules.penalty));
        delta = faith - before;
        unsigned keep = 0;
        for (unsigned i = 0; i < count; ++i)
            if (--effects[i].visits) effects[keep++] = effects[i];
        count = keep;
        streak = success ? streak + 1 : 0;
        bells = streak >= Data::rules.streak;
        if (bells) {
            streak = 0;
            if (count < capacity) effects[count++] = {-1,6,4};
            else bells = false;
        }
        leaveTrace();
        refreshSpirit();
        return !success ? Cue::Failure : bells ? Cue::Bells : Cue::Success;
    }
    int distance(const Finding& f, int x, int y) const {
        if (f.site < 0 || inside) return -1;
        auto site = Data::sites[f.site];
        int gap = Data::squared(x-site.x, y-site.y);
        return gap <= Data::rules.reach * Data::rules.reach ? gap : -1;
    }
    void examine(int x, int y) {
        if (inspect) inspect = inspect == count ? 1 : inspect + 1;
        else {
            inspect = 1;
            int nearest = -1;
            for (unsigned i = 0; i < count; ++i) {
                int d = distance(effects[i], x, y);
                if (d >= 0 && (nearest < 0 || d < nearest)) {
                    nearest = d;
                    inspect = i + 1;
                }
            }
        }
        canClean = distance(effects[inspect-1], x, y) >= 0;
    }
    Cue step(unsigned pressed, int x, int y) {
        Cue cue = Cue::None;
        if (timer && !--timer) {
            dirty = true;
            if (phase == Phase::Departing) arrive(visitor != Visitor::Apparition && !success);
            else if (visitor == Visitor::Apparition) {
                phase = Phase::Intrusion;
                if (count < capacity) effects[count++] = {-1,7,3};
                refreshSpirit();
                cue = Cue::Intrusion;
            } else {
                phase = Phase::Listening;
                node = Data::roots[random(sizeof Data::roots)];
            }
        }
        if (near != Data::reachable(x,y)) { near = !near; dirty = true; }
        if (!pressed) return cue;
        if (pressed & MD::Start) ru = !ru;
        else if ((pressed & MD::C) && count) examine(x,y);
        else if (inspect) {
            if (pressed & MD::B) inspect = 0;
            else if ((pressed & MD::A) && canClean) {
                for (unsigned i = inspect; i < count; ++i) effects[i-1] = effects[i];
                if (trace == inspect) trace = 0;
                else if (trace > inspect) --trace;
                --count;
                inspect = 0;
                refreshSpirit();
                dirty = true;
                return Cue::Clean;
            } else return cue;
        } else if (!inside) {
            if (!(pressed & MD::A) || !near) return cue;
            inside = true;
        } else if (pressed & MD::B) {
            inside = false;
            focus = 0;
        } else if (phase == Phase::Listening) {
            const int n = Data::story[node].count;
            if (pressed & MD::Up) focus = focus ? focus - 1 : n - 1;
            else if (pressed & MD::Down) focus = focus + 1 == n ? 0 : focus + 1;
            else if (pressed & MD::A) { dirty = true; return choose(); }
            else return cue;
        } else if ((pressed & MD::A) && (phase == Phase::Intrusion || phase == Phase::Result)) {
            phase = Phase::Departing;
            timer = pal ? 18 : 21;
        } else return cue;
        dirty = true;
        return Cue::Select;
    }
};
}
