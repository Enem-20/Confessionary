#include "../Walker.hpp"

namespace {
using namespace Church;
#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (false)

int check() {
    Walker pal, ntsc;
    constexpr auto hz50 = Speed::at(50), hz60 = Speed::at(60);
    CHECK(Data::reachable(pal.x()-scene.offsetX, pal.y()-scene.offsetY));
    for (int second = 0; second < 2; ++second) {
        for (int i = 0; i < 50; ++i) pal.walk(0,1,hz50);
        for (int i = 0; i < 60; ++i) ntsc.walk(0,1,hz60);
        int difference = pal.y()-ntsc.y();
        CHECK(difference >= -1 && difference <= 1);
        // 35 authored pixels per second, including ~3 pixels of initial acceleration.
        int advance = pal.y()-figure.y-35*second;
        CHECK(advance >= 31 && advance <= 33);
    }
    Walker right;
    for (int i = 0; i < 120; ++i) right.walk(1,0,hz60);
    CHECK(right.x() > figure.x && right.x() < figure.x+6);
    CHECK(!scene.walkable(right.x()+1,right.y()));
    for (int i = 0; i < 100; ++i) pal.walk(0,1,hz50);
    CHECK(!scene.walkable(pal.x(),pal.y()+1));
    CHECK(pal.y() > 200 && pal.y() < 208);

    // Try direction reversals and diagonals against the baked shape.
    unsigned seed = 5;
    for (int n = 0; n < 160; ++n) {
        seed = (seed * 25173 + 13849) & 65535;
        int dx = int((seed >> 4) % 3) - 1, dy = int((seed >> 10) % 3) - 1;
        for (int tick = 0; tick < 65; ++tick) {
            ntsc.walk(dx,dy,hz60);
            CHECK(scene.walkable(ntsc.x(),ntsc.y()));
        }
    }
    return 0;
}
}

extern "C" void _start() {
    register int status asm("d1") = check();
    register int syscall asm("d0") = 1;
    asm volatile("trap #0" :: "d"(status), "d"(syscall) : "memory");
    __builtin_unreachable();
}
