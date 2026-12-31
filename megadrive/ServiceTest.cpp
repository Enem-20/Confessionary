#include "Service.hpp"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace {
using namespace Church;
void require(bool ok, int line) {
    if (!ok) {
        std::fprintf(stderr, "Church service check failed at line %d\n", line);
        std::exit(1);
    }
}
#define CHECK(value) require(bool(value), __LINE__)
unsigned writes{}, restores{}, patterns{};
MD::Word screen[28][40]{};

void checkStory() {
    for (Byte root : Data::roots) {
        for (auto person : {Visitor::Parishioner, Visitor::Impostor, Visitor::Penitent}) {
            Session game;
            game.visitor = person;
            game.node = root;
            game.phase = Phase::Listening;
            game.inside = true;
            const auto& reply = Data::story[root].options[0];
            CHECK(reply.action == Action::ask);
            CHECK(game.step(MD::A,185,129) == Cue::Select);
            CHECK(game.node == (person == Visitor::Impostor ? reply.fake : reply.real));
            CHECK(game.phase == Phase::Listening);
            if (person == Visitor::Impostor) CHECK(game.step(MD::Up,185,129) == Cue::Select);
            CHECK(game.step(MD::A,185,129) == Cue::Success);
            CHECK(game.success && game.phase == Phase::Result);
            CHECK(game.faith == Data::rules.faith + Data::rules.reward);
        }
    }
}

void checkRounds(bool pal) {
    Session game;
    game.pal = pal;
    game.arrive(false);
    CHECK(!Data::reachable(160,195) && Data::reachable(185,129));
    CHECK(game.step(MD::A,160,195) == Cue::None);
    CHECK(!game.inside);
    CHECK(game.step(MD::A,185,129) == Cue::Select);
    unsigned arrivals{}, intrusions{}, bells{}, cleanups{};
    for (int turn = 0; turn < 1000; ++turn) {
        CHECK(game.inside && game.phase == Phase::Arriving);
        while (game.timer) game.step(0,185,129);
        if (game.phase == Phase::Intrusion) {
            ++intrusions;
            CHECK(game.visitor == Visitor::Apparition);
            CHECK(game.count && game.effects[game.count-1].kind == 7);
        } else {
            CHECK(game.phase == Phase::Listening);
            ++arrivals;
            bool correct = arrivals % 6 >= 2;
            bool banish = (game.visitor == Visitor::Impostor) == correct;
            game.step(MD::A,185,129);
            if (banish) game.step(MD::Down,185,129);
            auto result = game.step(MD::A,185,129);
            CHECK(game.success == correct && game.phase == Phase::Result);
            CHECK(game.faith >= 0 && game.faith <= 100 && game.spirit >= 0 && game.spirit <= 100);
            if (game.bells) ++bells;
            CHECK(result == (correct ? game.bells ? Cue::Bells : Cue::Success : Cue::Failure));
            if (game.trace && turn % 2) {
                const auto& site = Data::sites[game.effects[game.trace-1].site];
                game.step(MD::B,185,129);
                CHECK(!game.inside);
                game.step(MD::C,160,200);
                CHECK(game.inspect && !game.canClean);
                CHECK(game.step(MD::A,160,200) == Cue::None);
                game.step(MD::B,160,200);
                game.step(MD::C,site.x,site.y);
                auto count = game.count;
                CHECK(game.canClean && game.step(MD::A,site.x,site.y) == Cue::Clean);
                CHECK(!game.inspect && game.count == count-1 && !game.trace);
                game.step(MD::A,185,129);
                ++cleanups;
            }
        }
        CHECK(game.count <= 12);
        CHECK(game.step(MD::A,185,129) == Cue::Select);
        CHECK(game.phase == Phase::Departing && game.timer == (pal ? 18 : 21));
        while (game.phase == Phase::Departing) game.step(0,185,129);
        CHECK(game.timer == (pal ? 90 : 108));
    }
    CHECK(arrivals > 500 && intrusions && bells && cleanups);
}

void checkDisplay() {
    Service service;
    static_assert(sizeof service < 2048);
    service.start(false);
    CHECK(patterns == Font::empty + 1);
    auto draw = [&] {
        for (int n = 0; n < 10; ++n) {
            writes = 0;
            service.draw([](unsigned x, unsigned y) {
                CHECK(x >= 1 && x <= 38 && y >= 11 && y <= 24);
                screen[y][x] = 1;
                ++restores;
                ++writes;
            });
            CHECK(writes <= 90);
        }
        CHECK(writes == 0);
    };
    service.step(0,185,129);
    draw();
    auto ru = screen[0][3];
    CHECK(service.step(MD::Start,185,129) == Cue::Select);
    draw();
    CHECK(screen[0][3] != ru);
    CHECK(service.step(MD::A,185,129) == Cue::Select);
    while (service.framesLeft()) service.step(0,185,129);
    draw();
    CHECK(service.inside() && service.phase() == Phase::Listening && service.paused());
    CHECK(service.step(MD::A,185,129) == Cue::Select);
    service.step(MD::Down,185,129);
    CHECK(service.step(MD::A,185,129) == Cue::Failure);
    draw();
    service.step(MD::A,185,129);
    while (service.framesLeft()) service.step(0,185,129);
    CHECK(service.phase() == Phase::Intrusion && service.demon() && service.apparition());
    draw();
    service.step(MD::B,185,129);
    draw();
    CHECK(!service.paused() && !service.inside() && restores == 38*14);
    service.step(MD::C,185,129);
    CHECK(service.paused() && !service.inside());
    draw();
    service.step(MD::B,185,129);
    draw();
    CHECK(!service.paused() && restores == 2*38*14);
}
}

// Host-side VDP sink. Check CRAM and tile reservations alongside service logic.
namespace Alpha::Engine::MegaDrive {
void color(unsigned index, Word value) noexcept {
    CHECK(index >= 49 && index <= 56 && !(value & ~0xeee));
}
void tile(unsigned index, const Tile&) noexcept {
    CHECK(index == Church::Font::first + patterns++ && index < 1536);
}
void cell(unsigned x, unsigned y, Word value) noexcept {
    CHECK(x < 40 && y < 28 && (value & 0xe000) == 0xe000);
    CHECK((value & 0x7ff) >= Church::Font::first && (value & 0x7ff) < 1536);
    screen[y][x] = value;
    ++writes;
}
}

int main() {
    checkStory();
    checkRounds(false);
    checkRounds(true);
    checkDisplay();
    std::printf("Church HUD and service use %zu bytes, %u font tiles\n", sizeof(Church::Service), patterns);
}
