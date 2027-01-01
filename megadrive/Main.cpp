#include <Alpha/Engine/Engine.hpp>
#include "Walker.hpp"
#include "Service.hpp"

namespace Church {
using namespace Alpha::Engine;
using Host = MD::CartridgeRuntime<1, Sprite>;
using MD::Sound;

static unsigned actions(GameInput pad) {
    unsigned mask{};
    if (pad.down(GameButton::Square)) mask |= MD::A;
    if (pad.down(GameButton::Cross)) mask |= MD::B;
    if (pad.down(GameButton::Circle)) mask |= MD::C;
    if (pad.down(GameButton::Start)) mask |= MD::Start;
    if (pad.down(GameButton::Up)) mask |= MD::Up;
    if (pad.down(GameButton::Down)) mask |= MD::Down;
    return mask;
}

static void sound(auto& audio, Cue cue) {
    switch (cue) {
        case Cue::None: return;
        case Cue::Select: audio.play(Sound::tone(540,820,5),7); break;
        case Cue::Success: audio.play(Sound::fm(660,22,3,5),10); break;
        case Cue::Failure: audio.play(Sound::tone(265,91,20),9); break;
        case Cue::Bells: audio.play(Sound::fm(880,48,5,7),11); break;
        case Cue::Intrusion: audio.play(Sound::noise(MD::Noise::WhiteLow,20),7); break;
        case Cue::Clean: audio.play(Sound::tone(490,1310,12),8); break;
    }
}

constexpr unsigned marks = Font::first - 8;
constexpr auto goodMark = MD::TileMaterial::fromIndex(marks, 3);
constexpr auto badMark = MD::TileMaterial::fromIndex(marks + 4, 3);
constexpr unsigned visitors = marks - 8*figure.frames;
static_assert(scene.tileCount <= visitors);

// Reuse the walk cycle, with a cool ramp in the unused half of the font
// palette. The 68000 uploads already packed patterns once during boot.
struct Guests { MD::Tile art[8*figure.frames]{}; };
consteval Guests guestTiles() {
    Guests guests;
    const unsigned palette = (figure.attributes >> 13) * 16;
    for (unsigned i=0; i<8*figure.frames; ++i) {
        auto tile = scene.tiles[(figure.attributes & 0x7ff) + i];
        for (auto& row : tile.rows) {
            unsigned result{};
            for (unsigned n=0; n<32; n+=4) {
                auto index = (row >> n) & 15;
                if (!index) continue;
                auto c = scene.colors[palette+index];
                unsigned light = (c&14) + 2*((c >> 4)&14) + ((c >> 8)&14);
                result |= (9u + (light*6 + 28)/56) << n;
            }
            row = result;
        }
        guests.art[i] = tile;
    }
    return guests;
}
constexpr MD::TileActor guest{0,0,0,figure.anchorX,figure.anchorY,
                              MD::TileMaterial::fromIndex(visitors, 3).attributes(),figure.frames};
static void uploadMarks() {
    static constexpr auto guests = guestTiles();
    static constexpr MD::Word ramp[]{0x200,0x642,0x864,0xa86,0xca8,0xeca,0xeee};
    for (unsigned i=0; i<7; ++i) MD::color(57+i,ramp[i]);
    for (unsigned i=0; i<8*figure.frames; ++i) MD::tile(visitors+i,guests.art[i]);
    constexpr MD::Tile shape{{0,0,0,0,0x1,0x14,0x142,0x1422}};
    for (unsigned i=0; i<8; ++i) {
        MD::Tile tile{};
        for (unsigned j=0; j<8; ++j) {
            unsigned row = shape.rows[i&1 ? 7-j : j];
            if (i&4) row |= (row & 0x4444) >> 2;
            if (i&2) {
                unsigned flipped{};
                for (int k=0; k<8; ++k) { flipped = (flipped<<4) | (row&15); row >>= 4; }
                row = flipped;
            }
            tile.rows[j] = row;
        }
        MD::tile(marks+i,tile);
    }
}

// Both paths end at the interactable. Index by the service timer so
// a PAL frame and an NTSC frame need the same two byte loads.
struct RoutePoint { signed char dx, dy; };
constexpr int door = Data::booth.x + 5, endY = Data::booth.y + 11;
template<int Duration>
struct Routes {
    RoutePoint line[Duration+1]{}, apparition[Duration+1]{};
    consteval Routes() {
        constexpr int turn = (Duration*3+2)/5;
        static_assert(door>=133 && door<=248 && endY>=31 && endY<=255);
        for (int i = 0; i < Duration; ++i) {
            auto& p = line[Duration-i];
            if (i < turn) {
                p.dx = 120-door+(door-120)*i/turn;
                p.dy = 158-endY;
            } else p.dy = 158-endY+(endY-158)*(i-turn)/(Duration-turn);
            auto& a = apparition[Duration-i];
            a.dx = 260-door+(door-260)*i/Duration;
            a.dy = 155-endY+(endY-155)*i/Duration;
        }
    }
    constexpr auto at(unsigned left, bool shadow) const {
        return shadow ? apparition[left] : line[left];
    }
};

struct Application {
    Walker player;
    Service service;
    Speed speed{};
    bool pal{};
    Status start(Host&) {
        pal = MD::pal();
        speed = pal ? Speed::at(50) : Speed::at(60);
        scene.upload();
        uploadMarks();
        service.start(pal);
        return {};
    }

    void procession(auto& layer) const {
        const unsigned duration = pal ? 90 : 108;
        const unsigned elapsed = service.phase() == Phase::Arriving ? duration-service.framesLeft() : duration;
        int x = door, y = endY;
        unsigned frame = 2;
        if (elapsed < duration) {
            static constexpr Routes<90> slow;
            static constexpr Routes<108> fast;
            const auto left = service.framesLeft();
            auto p = pal ? slow.at(left,service.apparition()) : fast.at(left,service.apparition());
            x += p.dx;
            y += p.dy;
            frame = (elapsed >> 2) & 7;
        }
        if (service.phase() == Phase::Departing) y -= (int(pal ? 18 : 21)-int(service.framesLeft())) >> 2;
        guest.draw(layer,x+scene.offsetX,y+scene.offsetY,frame,service.apparition());
        for (int i = 0; i < 2; ++i)
            guest.draw(layer, 102-18*i+scene.offsetX,158+scene.offsetY,2,false);
        if (service.demon()) layer.sprite(x-8+scene.offsetX,y-31+scene.offsetY,badMark);
    }

    Status frame(Host& game, float dt) {
        auto pad = game.input();
        auto cue = service.step(actions(pad),player.x()-scene.offsetX,player.y()-scene.offsetY);
        sound(game.audio(),cue);
        if (service.paused()) player.stop();
        else {
            int dx = pad.held(GameButton::Right)-pad.held(GameButton::Left);
            int dy = pad.held(GameButton::Down)-pad.held(GameButton::Up);
            if (player.walk(dx,dy,speed)) game.audio().play(Sound::noise(MD::Noise::WhiteMedium,2),3);
            auto& layer = game.draw();
            player.draw(layer);
            service.eachTrace([&](int x,int y,bool good) {
                layer.sprite(x-8+scene.offsetX,y-8+scene.offsetY,good ? goodMark : badMark);
            });
            procession(layer);
        }
        if (auto status = game.tick(dt,false); !status) return status;
        service.draw([](unsigned x,unsigned y) { scene.restore(x,y); });
        return {};
    }
};
}

extern "C" void alphaMain() {
    if (!Alpha::Engine::Game::launch<Church::Application,Church::Host>()) {
        Church::MD::color(0,0x00e);
        Church::MD::display(true);
    }
}
