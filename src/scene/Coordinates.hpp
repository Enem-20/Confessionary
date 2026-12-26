#pragma once

#include <Alpha/Engine/Point2D.hpp>
#include <bit>

namespace Gameplay {
struct Coordinates {
    using Point = Alpha::Engine::Point2D;
    static constexpr float pixelsPerUnit = 10;
    static constexpr float originX = 160;
    float originY{120};

    static bool same(Point a, Point b) {
        return std::bit_cast<unsigned>(a.x) == std::bit_cast<unsigned>(b.x) &&
               std::bit_cast<unsigned>(a.y) == std::bit_cast<unsigned>(b.y);
    }
    static Point physics(Point pixel, Point offset) {
        return pixel * (1.f / pixelsPerUnit) + Point{offset.x, -offset.y};
    }
    Point origin() const { return {originX / pixelsPerUnit, originY / pixelsPerUnit}; }
    Point world(Point p) const {
        return {(p.x - originX) / pixelsPerUnit, (originY - p.y) / pixelsPerUnit};
    }
    Point pixels(Point p) const {
        return {originX + p.x * pixelsPerUnit, originY - p.y * pixelsPerUnit};
    }
};
}
