#pragma once

#include "components/Boundary.hpp"
#include <Alpha/Engine/Point2D.hpp>
#include <span>

namespace Gameplay {
// Keep the scene marker empty so existing scenes and saves retain their layout.
// Both the physics budget and the spawner use this mapping.
inline constexpr std::span<const Alpha::Engine::Point2D> boundaryShape(const Components::Boundary&) {
    static constexpr Alpha::Engine::Point2D church[]{
#include "data/Boundary.inc"
    };
    return church;
}
}
