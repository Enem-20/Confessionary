#include "Touch.hpp"
#include <Alpha/Engine/DialogueInput.hpp>
#include <Alpha/Engine/PlayerInput2D.hpp>
#include <cstdio>
#include <vector>

using namespace Alpha::Engine;

static UI::DialogueInput sample(Touch& touch) {
    auto keys = UI::DialogueInput::keyboard(touch);
    keys.applyPad(touch.pad());
    return keys;
}

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "Touch check failed at %d: %s\n", __LINE__, #test); return 1; } } while (false)

int main() {
    Touch t;
    t.resize(854, 480);
    t.down(14, 53, 336);
    CHECK(t.stick() == Point2D{});
    t.move(14, 53, 290);
    t.down(20, 800, 360);
    CHECK(t.pad().held(GameButton::Cross) && sample(t).primary && sample(t).up);
    Controls2D motion;
    motion.applyPad(t.pad(), t.stick(), t.look());
    CHECK(motion.direction.y == 1.f && motion.aim == motion.direction);
    t.down(30, 800, 432);
    t.move(30, 803, 432);
    CHECK(t.camera() == Point2D{});
    t.move(30, 850, 432);
    CHECK(t.camera().x == 1 && t.camera().y == 0 && t.look() == t.camera());
    CHECK(t.stick().y == 1 && t.pad().held(GameButton::Cross));
    t.move(30, 724, 120);
    CHECK(t.camera().x < 0 && t.camera().y > 0 && std::abs(t.camera().length()-1) < .0001f);
    t.up(30, 724, 120);
    CHECK(t.camera() == Point2D{} && t.look() == t.stick());
    t.endFrame();
    CHECK(!sample(t).up && !sample(t).primary && t.pad().held(GameButton::Cross));
    t.move(14, 96, 293);
    CHECK(std::abs(t.stick().length() - 1.f) < .0001f);
    t.down(7, 335, 250);
    CHECK(sample(t).click && sample(t).x == 114 && sample(t).y == 125);
    CHECK(t.look() == Point2D{});
    t.move(7, 351, 223);
    t.move(20, 432, 245);
    t.up(20, 432, 245);
    CHECK(!t.pad().held(GameButton::Cross) && sample(t).downMouse && sample(t).x == 114);
    t.endFrame();
    CHECK(!sample(t).click && sample(t).hover && sample(t).x == 122);
    t.up(7, 352, 224);
    CHECK(sample(t).release && !sample(t).hover && t.look() == t.stick());
    t.move(14, 53, 395);
    CHECK(sample(t).down);
    t.up(14, 53, 395);
    CHECK(t.stick() == Point2D{});
    t.endFrame();
    // A tap between ticks must reach the original widget, even if the
    // finger moves outside the central viewport before the next frame.
    t.down(0, 108, 240);
    t.up(0, 45, 230);
    auto tap = sample(t);
    CHECK(tap.click && tap.release && !tap.downMouse && tap.x == .5f && tap.y == 120);
    CHECK(!t.pointer()->releaseInside);
    t.endFrame();
    CHECK(!sample(t).click && !sample(t).release && !sample(t).hover);
    t.down(0, 800, 240);
    t.up(0, 800, 240);
    CHECK(sample(t).cancel);
    t.endFrame();
    CHECK(!sample(t).cancel);
    t.down(31, 800, 120);
    t.down(10, 53, 120);
    CHECK(sample(t).inspect && sample(t).language);
    t.down(15, 835, 432);
    CHECK(t.camera().x > .8f);
    t.cancel();
    CHECK(!t.pad().buttons && !t.pad().pressed && !sample(t).click && t.camera() == Point2D{});
    t.down(12, 720, 123);
    t.resize(960, 480);
    CHECK(!sample(t).downMouse && !sample(t).click);
    t.resize(0, 0);
    t.down(0, 0, 0);
    CHECK(!sample(t).click);
    t.draw(nullptr, 0);

    constexpr std::uint32_t guard = 0x33123456;
    for (int width : {640, 680, 768, 853, 854, 960, 1200}) {
        const int stride = width + 13;
        const int margin = (width - 640) / 2;
        t.resize(width, 480);
        t.down(3, float(margin + 320), 240);
        CHECK(sample(t).x == 160 && sample(t).y == 120);
        t.down(2, float(margin / 2), 350);
        t.move(2, 500, 336);
        std::vector<std::uint32_t> pixels(stride * 480, guard);
        t.draw(pixels.data(), width - 1);
        CHECK(std::all_of(pixels.begin(), pixels.end(), [](auto v) { return v == guard; }));
        t.draw(pixels.data(), stride);
        int painted{};
        for (int y = 0; y < 480; ++y)
            for (int x = 0; x < stride; ++x)
                if (pixels[y * stride + x] != guard) {
                    CHECK(x < width && (x < margin || x >= margin + 640));
                    ++painted;
                }
        CHECK((painted != 0) == (width > 640));
    }
    std::puts("Touch OK");
}
