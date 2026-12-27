#pragma once

#include "scene/Viewport.hpp"
#include "dialogue/DialogueState.hpp"
#include "scene/SceneTypes.hpp"
#include <Alpha/Engine/LightField2D.hpp>
#include <vector>

namespace Gameplay {
struct PathState;
struct SpriteState;
struct ViewState;

class LayerSystem {
    using Material = Alpha::Engine::Material;
    struct Sprite {
        unsigned index;
        float width, height, z;
    };
    std::vector<Sprite> sprites_;
    std::vector<unsigned> lights_;
    std::vector<Alpha::Engine::LightSource2D> sources_;
    Alpha::Engine::LightField2D lighting_;
    std::vector<unsigned> heightLayers_;
    Point mouse_{};
    static bool active(Scenes& scenes, Runtime& runtime, int index);
    void backdrop(Canvas& canvas, const ViewState& world, const DialogueState& ui) const;
    void heightLayer(unsigned index, Canvas& canvas, Runtime& runtime, Scenes& scenes,
                     const ViewState& world) const;
    bool light(Runtime& runtime, Scenes& scenes, Region view, const ViewState& world);

  public:
    static constexpr auto phase = FramePhase::Rendering;
    Status start(Runtime& runtime, Scenes& scenes, const ViewState& world);
    Status update(Runtime&, Scenes&, float, const Commands& keys);
    Status draw(Runtime& runtime, Scenes& scenes, const ViewState& world, const PathState& paths, const DialogueState& ui,
                const SpriteState& sprites);
};
}
