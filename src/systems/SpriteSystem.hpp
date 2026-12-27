#pragma once

#include "rendering/SpriteState.hpp"

namespace Gameplay {
struct ServiceState;
struct VisionState;

struct SpriteSystem {
    static constexpr auto phase = Phases::Sprites;
    static constexpr auto bufferedArchiveFor = "ChurchSprite";
    using Resource = SpriteState;
    Status start(Runtime& runtime, Scenes& scenes, const ViewState& world, MovementState& movement,
                 VisionState& vision, SpriteState& render);
    Status update(Runtime&, Scenes&, float, const Commands&, const ViewState& world, MovementState& movement,
                  const ServiceState& state, const VisionState& vision, SpriteState& render);
    Status draw(Runtime& runtime, Scenes& scenes, const ViewState& world, const ServiceState& state,
                MovementState& movement, VisionState& vision, SpriteState& render);
};
}
