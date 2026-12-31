#include "GameSession.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
#include <string_view>
#include <chrono>
using Clock = std::chrono::steady_clock;
Clock::time_point fixedTime() asm("__wrap__ZNSt6__ndk16chrono12steady_clock3nowEv");
#if CONFESSIONARY_FULL
#include <pthread.h>
Clock::time_point systemTime() asm("__real__ZNSt6__ndk16chrono12steady_clock3nowEv");
const auto gameThread = pthread_self();
#endif
Clock::time_point fixedTime() {
#if CONFESSIONARY_FULL
    if (!pthread_equal(pthread_self(), gameThread)) return systemTime();
#endif
    return Clock::time_point{Clock::duration{123456}};
}

using namespace Mobile;
void check(Status status) {
    if (!status) {
        std::fprintf(stderr, "Game error: %s\n", status.error().c_str());
        std::exit(1);
    }
}
int main(int argc, char** argv) {
    assert(argc >= 2);
    auto* f = std::fopen(argv[1], "rb");
    assert(f);
    std::fseek(f,0,SEEK_END);
    std::vector<unsigned char> data(std::ftell(f));
    std::rewind(f);
    assert(std::fread(data.data(), 1, data.size(), f) == data.size());
    std::fclose(f);
    constexpr unsigned width=854, height=480;
    std::vector<std::uint32_t> rgba(width * height);
    for (int run = 0; run < 2; ++run) {
        check(start(data.data(), data.size(), nullptr));
        auto draw = [&](float dt = 1.f / 60) { check(frame(rgba.data(), width, height, width, dt)); };
        draw();
        const auto begin = player();
        auto picture = [&](const char* path) {
            if (argc <= 2 || run || std::string_view(argv[2]) == "benchmark") return;
            auto* output = std::fopen(path,"wb");
            assert(output);
            assert(std::fwrite(rgba.data(), 4, rgba.size(), output) == rgba.size());
            std::fclose(output);
        };
        picture("Church.rgba");
        if (!run) {
            auto tap = [&](int x, int y) {
                controls().down(3, x, y);
                controls().up(3, x, y);
                draw();
            };
            tap(800, 360);
            for (int step = 0; step < 30; ++step) draw(1.f / 15);
            picture("Dialogue.rgba");
            auto dialogue = rgba;
            tap(53, 120);
            picture("Russian.rgba");
            unsigned changed = 0;
            for (unsigned y = 0; y < height; ++y)
                for (unsigned x = 107; x < 747; ++x)
                    changed += rgba[y * width + x] != dialogue[y * width + x];
            std::fprintf(stderr, "Language switched, changed pixels %u\n", changed);
            assert(changed > 1000);
            tap(800, 360);
            picture("Choice.rgba");
            tap(800, 240);
        }
        controls().down(1, 53, 336);
        controls().move(1, 96, 336);
        for (int i=0; i<15; ++i) draw();
        controls().up(1,96,336);
        auto end = player();
        std::fprintf(stderr,"Player %f,%f -> %f,%f\n", begin.x,begin.y,end.x,end.y);
        picture("Move.rgba");
        assert(begin != end);
        controls().down(2,800,120);
        draw();
        controls().up(2,800,120);
        picture("Inspect.rgba");
#if CONFESSIONARY_FULL
        if (!run && (argc <= 2 || std::string_view(argv[2]) != "benchmark")) {
            assert(sceneCount() == 6 && scene() == 0);
            auto changes = [&](const auto& before) {
                unsigned count{};
                for (int y = 0; y < 480; ++y)
                    for (int x = 107; x < 747; ++x)
                        count += before[y * width + x] != rgba[y * width + x];
                return count;
            };
            auto pan = [&] {
                auto before = rgba;
                controls().down(7,800,432);
                controls().move(7,845,432);
                draw(.05f);
                controls().up(7,845,432);
                std::fprintf(stderr, "Camera scene %u changed %u pixels\n", scene(), changes(before));
                assert(changes(before) > 500);
            };
            pan();
            picture("Pan.rgba");
            auto change = [&](int x, unsigned expected) {
                controls().down(7,800,432);
                controls().move(7,845,432);
                controls().down(3,x,36);
                controls().up(3,x,36);
                draw();
                assert(scene() == expected && controls().camera() == Alpha::Engine::Point2D{});
                std::fprintf(stderr,"Scene %u loaded\n", scene());
            };
            const char* names[]{"Church.rgba","TestMole.rgba","TestEnem.rgba","TestAsuart.rgba",
                                "SampleScene.rgba","Model.rgba"};
            for (unsigned i = 1; i < sceneCount(); ++i) {
                change(800,i);
                picture(names[i]);
            }
            pan();
            picture("Orbit.rgba");
            change(800,0);
            change(53,sceneCount()-1);
            change(800,0);
        }
#endif
        stop();
    }
}
