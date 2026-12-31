#pragma once
#include <Chapel.hpp>
#include "ServiceRules.hpp"

namespace Church {
inline constexpr auto& scene = Chapel::scene;
inline constexpr auto& figure = Chapel::actors[0];
static_assert(scene.actorCount == 1 && figure.frames == 8 && scene.walkable(figure.x, figure.y));

struct Speed {
    int normal, diagonal, acceleration, brake;
    static consteval Speed at(int hz) {
        constexpr int scale = 10 * 256; // world units to Q8 pixels
        const double velocity = Data::speed * scale / hz;
        return {int(velocity+.5), int(velocity*.70710678+.5),
                int(Data::acceleration * scale / (hz*hz)+.5), int(Data::deceleration * scale / (hz*hz)+.5)};
    }
};
static_assert(Speed::at(50).normal <= 256 && Speed::at(60).acceleration > 0 && Speed::at(60).brake > 0,
              "A step must fit in one collision pixel");

class Walker {
    int x_{figure.x*256}, y_{figure.y*256}, vx_{}, vy_{};
    unsigned stride_{2 * 512};
    bool left_{};
    static int approach(int current, int target, int delta) {
        if (current < target - delta) return current+delta;
        if (current > target + delta) return current-delta;
        return target;
    }
    static int rounded(int q) { return (q+128) >> 8; }
public:
    int x() const { return rounded(x_); }
    int y() const { return rounded(y_); }
    void stop() { vx_ = vy_ = 0; stride_ = 2 * 512; }
    bool walk(int dx, int dy, const Speed& speed) {
        if (!(dx || dy || vx_ || vy_)) return false;
        if (dx) left_ = dx < 0;
        const int v = dx && dy ? speed.diagonal : speed.normal;
        vx_ = approach(vx_, dx*v, dx ? speed.acceleration : speed.brake);
        vy_ = approach(vy_, dy*v, dy ? speed.acceleration : speed.brake);
        if (vx_ && !scene.walkable(rounded(x_+vx_), y())) vx_ = 0;
        x_ += vx_;
        if (vy_ && !scene.walkable(x(), rounded(y_+vy_))) vy_ = 0;
        y_ += vy_;
        const unsigned vx = vx_ < 0 ? -vx_ : vx_, vy = vy_ < 0 ? -vy_ : vy_;
        if (!(vx || vy)) { stop(); return false; }
        const auto step = vx > vy ? vx + (vy*3 >> 3) : vy + (vx*3 >> 3);
        stride_ = (stride_+step) & 4095;
        return stride_ < step;
    }
    void draw(auto& layer) const { figure.draw(layer, x(), y(), stride_ >> 9, left_); }
};
}
