#include "ViewSystem.hpp"
#include "components/View2D.hpp"
#include "scene/Viewport.hpp"

namespace Gameplay {
Status ViewSystem::select(Runtime& runtime, Scenes& scenes, ViewState& state) {
    int selected = -1;
    int priority{};
    auto result = cameras.each(scenes, runtime, [&](unsigned index, Object& obj) {
        const auto& settings = *obj.getComponent<Components::View2D>();
        if (selected < 0 || settings.priority > priority) {
            selected = int(index);
            priority = settings.priority;
        }
    });
    if (!result) return result;
    const bool changed = selected != state.camera;
    if (selected < 0) {
        if (changed) {
            const auto time = state.time;
            state = {};
            state.time = time;
        }
        return {};
    }
    state.priority = priority;
    auto& obj = *scenes.object(runtime, selected);
    const auto& settings = *obj.getComponent<Components::View2D>();
    state.camera = selected;
    state.player = settings.player;
    state.originY = settings.originY;
    state.view.centre = state.position(obj);
    state.view.halfHeight = std::clamp(settings.halfHeight, .1f, 1000.f);
    state.cameraZ = settings.cameraZ;
    state.fov = settings.fov;
    state.sky = settings.sky;
    auto byte = [](float n) { return unsigned(255 * std::clamp(n, 0.f, 1.f) + .5f); };
    state.background = (byte(settings.r) << 16) | (byte(settings.g) << 8) | byte(settings.b);
    return {};
}

Status ViewSystem::start(Runtime& runtime, Scenes& scenes, ViewState& state) {
    return select(runtime, scenes, state);
}

Status ViewSystem::update(Runtime& runtime, Scenes& scenes, float dt, const Commands&, ViewState& state) {
    if (auto result = select(runtime, scenes, state); !result) return result;
    state.time += dt;
    auto area = bounds(runtime, scenes);
    state.view.halfWidth = state.view.halfHeight * std::max(1, area.w) / std::max(1, area.h);
    return {};
}
}
