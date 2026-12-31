#pragma once

#include <Alpha/Contracts/Graphics.hpp>
#include <Alpha/Engine/GameInput.hpp>
#include <Alpha/Engine/Point2D.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>

// All events and drawing use the same logical surface. Only the centered
// 320x240 game region emits mouse events. Each side control captures one ID.
class Touch {
    using Button = Alpha::Engine::GameButton;
    using Point = Alpha::Engine::Point2D;
    using Pixel = std::uint32_t;
    struct Disc {
        int x{}, y{}, radius{}, id{-1};
        bool hit(float px, float py, float pad) const {
            const float dx = px - x, dy = py - y, r = radius + pad;
            return dx * dx + dy * dy <= r * r;
        }
    };
    static constexpr Button actions_[]{Button::L1, Button::R1, Button::Circle, Button::Cross};
    Disc buttons_[4], base_, camera_;
    Alpha::Engine::GameInput pad_{};
    Alpha::Engine::PointerState pointer_{};
    Point stick_{}, cursor_{}, pan_{};
    int sceneStep_{};
    int width_{}, height_{}, margin_{}, gameWidth_{}, pointerId_{-1}, vertical_{};

    void steer(float x, float y) {
        const Point delta{x - base_.x, base_.y - y};
        const float d = delta.length(), dead = base_.radius * .15f;
        const float amount = std::min(1.f, (d - dead) / (base_.radius * .60f));
        stick_ = d > dead ? delta * (amount / d) : Point{};
        // Generate menu edges with hysteresis, without replacing the analog
        // stick by digital movement in Controls2D::applyPad.
        const int next = stick_.y > .55f ? 1 : stick_.y < -.55f ? -1 :
                         stick_.y * vertical_ > .32f ? vertical_ : 0;
        if (next && next != vertical_) pad_.pressed |= unsigned(next > 0 ? Button::Up : Button::Down);
        vertical_ = next;
    }
    void position(float x, float y) {
        cursor_ = {(x - margin_) * 320 / gameWidth_, y * 240 / height_};
        if (!pointer_.pressed) updatePointer();
    }
    bool inside() const {
        return cursor_.x >= 0 && cursor_.x < 320 && cursor_.y >= 0 && cursor_.y < 240;
    }
    void updatePointer() {
        pointer_.x = cursor_.x;
        pointer_.y = cursor_.y;
        pointer_.inside = pointer_.down && inside();
    }

    // WINDOW_FORMAT_RGBA_8888 on ARM. Opaque rings keep their colors stable
    // even when the native surface reuses a previous buffer.
    struct Canvas {
        Pixel* pixels;
        int stride;
        void rect(int x, int y, int w, int h, Pixel color) const {
            for (int row = 0; row < h; ++row)
                std::fill_n(pixels + (y + row) * stride + x, w, color);
        }
        void disc(int x, int y, int r, Pixel color) const {
            for (int dy = -r; dy <= r; ++dy) {
                const int dx = int(std::sqrt(float(r * r - dy * dy)));
                rect(x - dx, y + dy, 2 * dx + 1, 1, color);
            }
        }
        void symbol(Button key, int x, int y, int r, Pixel color, Pixel fill) const {
            const int unit = std::max(1, r / 8);
            if (key == Button::Circle) {
                disc(x, y, r * 2 / 5, color);
                disc(x, y, r * 2 / 5 - unit, fill);
            } else if (key == Button::Cross) {
                for (int dy = -r / 3; dy <= r / 3; ++dy) {
                    rect(x + dy - unit, y + dy, unit * 2 + 1, 1, color);
                    rect(x - dy - unit, y + dy, unit * 2 + 1, 1, color);
                }
            } else {
                constexpr unsigned glyphs[]{
                    0b1000'1000'1000'1000'1111, // L
                    0b1110'1001'1110'1010'1001, // R
                    0b0010'0110'0010'0010'0111  // 1
                };
                for (int letter = 0; letter < 2; ++letter) {
                    const auto bits = glyphs[letter ? 2 : key == Button::R1];
                    for (int bit = 0; bit < 20; ++bit)
                        if ((bits >> (19 - bit)) & 1)
                            rect(x + (bit % 4 - 4 + letter * 4) * unit,
                                 y + (bit / 4 - 2) * unit - unit / 2, unit, unit, color);
                }
            }
        }
    };
  public:
    void resize(int width, int height) {
        if (width == width_ && height == height_) return;
        cancel();
        width_ = width;
        height_ = height;
        gameWidth_ = height * 4 / 3;
        margin_ = (width - gameWidth_) / 2;
        const int left = margin_ / 2, right = width - 1 - left;
        const int r = std::min(margin_ * 2 / 5, height / 12);
        buttons_[0] = {left, height / 4, r};
        buttons_[1] = {right, height / 4, r};
        buttons_[2] = {right, height / 2, r};
        buttons_[3] = {right, height * 7 / 10, r};
        base_ = {left, height * 7 / 10, std::min(margin_ * 9 / 20, height / 7)};
        camera_ = {right, height * 9 / 10, std::min(margin_ * 9 / 20, height * 9 / 100)};
    }
    void cancel() {
        for (auto& button : buttons_) button.id = -1;
        camera_.id = base_.id = pointerId_ = -1;
        sceneStep_ = 0;
        pad_ = {};
        pointer_ = {.drawableWidth = 320, .drawableHeight = 240};
        stick_ = cursor_ = pan_ = {};
        vertical_ = 0;
    }
    void down(int id, float x, float y) {
        if (id < 0 || !(x >= 0 && x < width_ && y >= 0 && y < height_)) return;
        if (x >= margin_ && x < margin_ + gameWidth_) {
            if (pointerId_ >= 0) return;
            pointerId_ = id;
            pointer_.down = true;
            pointer_.pressed = false;
            position(x, y);
            pointer_.pressed = pointer_.pressInside = pointer_.hasEdgePositions = true;
            pointer_.pressX = cursor_.x;
            pointer_.pressY = cursor_.y;
            return;
        }
        if (buttons_[0].radius < 8) return;
#if CONFESSIONARY_FULL
        if (y < height_ * .15f) {
            sceneStep_ = x < margin_ ? -1 : 1;
            return;
        }
#endif
        if (x >= margin_ + gameWidth_ && y >= height_ * .8f) {
            if (camera_.id < 0) {
                camera_.id = id;
                move(id, x, y);
            }
            return;
        }
        if (x < margin_ && y >= height_ * .43f) {
            if (base_.id < 0) {
                base_.id = id;
                steer(x, y);
            }
            return;
        }
        for (unsigned i = 0; i < 4; ++i)
            if (buttons_[i].id < 0 && buttons_[i].hit(x, y, height_ * .04f)) {
                buttons_[i].id = id;
                pad_.buttons |= unsigned(actions_[i]);
                pad_.pressed |= unsigned(actions_[i]);
                return;
            }
    }
    void move(int id, float x, float y) {
        if (id < 0 || !std::isfinite(x) || !std::isfinite(y)) return;
        if (id == base_.id) steer(x, y);
        else if (id == camera_.id) {
            const Point delta{x - camera_.x, camera_.y - y};
            const float d = delta.length(), dead = camera_.radius * .16f;
            const float u = std::clamp((d - dead) / (camera_.radius * .66f), 0.f, 1.f);
            pan_ = u > 0 ? delta * (u * (.4f + .6f * u) / d) : Point{};
        }
        else if (id == pointerId_) position(x, y);
    }
    void up(int id, float x, float y) {
        if (id < 0) return;
        if (id == base_.id) {
            stick_ = {};
            vertical_ = 0;
            base_.id = -1;
        } else if (id == camera_.id) {
            pan_ = {};
            camera_.id = -1;
        } else if (id == pointerId_) {
            pointerId_ = -1;
            pointer_.down = false;
            position(x, y);
            pointer_.released = pointer_.hasEdgePositions = true;
            pointer_.releaseX = cursor_.x;
            pointer_.releaseY = cursor_.y;
            pointer_.releaseInside = inside();
        } else for (unsigned i = 0; i < 4; ++i)
            if (buttons_[i].id == id) {
                buttons_[i].id = -1;
                pad_.buttons &= ~unsigned(actions_[i]);
            }
    }
    void endFrame() {
        sceneStep_ = 0;
        pad_.pressed = 0;
        pointer_.pressed = pointer_.released = pointer_.hasEdgePositions = false;
        pointer_.pressInside = pointer_.releaseInside = false;
        updatePointer();
    }
    Alpha::Engine::GameInput pad() const { return pad_; }
    Point stick() const { return stick_; }
    Point look() const { return camera_.id >= 0 ? pan_ : pointer_.inside ? Point{} : stick_; }
    Point camera() const { return pan_; }
    int sceneStep() const { return sceneStep_; }
    const Alpha::Engine::PointerState* pointer() const { return &pointer_; }
    // DialogueInput::keyboard uses this adapter only for its pointer. All
    // control buttons and joystick directions are supplied via applyPad.
    bool isKeyPressed(int) const { return false; }
    bool isKeyDown(int) const { return false; }

    void draw(Pixel* rgba, int stride) const {
        if (!rgba || stride < width_ || buttons_[0].radius < 8) return;
        const Canvas canvas{rgba, stride};
        constexpr Pixel ink = 0xff1e1919, gold = 0xffa5c9ea, bronze = 0xff536e91, ivory = 0xffd3e3f5;
        for (unsigned i = 0; i < 4; ++i) {
            auto [x, y, radius, id] = buttons_[i];
            const bool active = id >= 0 || pad_.down(actions_[i]);
            const Pixel fill = active ? gold : ink;
            canvas.disc(x, y, radius, active || i == 3 ? gold : bronze);
            canvas.disc(x, y, radius - std::max(1, radius / 16), fill);
            canvas.symbol(actions_[i], x, y, radius, active ? ink : ivory, fill);
        }
        auto joystick = [&](Disc base, Point axis, bool camera) {
            auto [x, y, r, id] = base;
            canvas.disc(x, y, r, id < 0 ? bronze : gold);
            canvas.disc(x, y, r - std::max(1, r / 20), ink);
            const int knob = r * 2 / 5;
            x += int(axis.x * (r - knob));
            y -= int(axis.y * (r - knob));
            canvas.disc(x, y, knob, id < 0 ? gold : ivory);
            if (camera) {
                canvas.disc(x, y, knob * 2 / 3, ink);
                canvas.disc(x, y, knob / 3, ivory);
            }
        };
        joystick(base_, stick_, false);
        joystick(camera_, pan_, true);
#if CONFESSIONARY_FULL
        for (int side : {-1, 1}) {
            const int x = side < 0 ? base_.x : camera_.x;
            const int y = height_ * 3 / 40, r = buttons_[0].radius / 3;
            for (int i = -r; i <= r; ++i)
                canvas.rect(x + side * (r / 2 - std::abs(i)) - r / 4, y + i, r / 2 + 1, 1, gold);
        }
#endif
    }
};
