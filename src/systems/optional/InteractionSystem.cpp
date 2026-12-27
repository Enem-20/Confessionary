#include "InteractionSystem.hpp"
#include "components/InteractionText.hpp"
#include "components/Interactive.hpp"
#include "components/Interactor.hpp"
#include "components/Obstacle.hpp"
#include "components/PlayerBody.hpp"
#include "scene/Viewport.hpp"
#include "movement/Controller.hpp"
#include "input/Commands.hpp"
#include "dialogue/DialogueState.hpp"
#include "movement/MovementState.hpp"
#include <cstdio>

namespace Gameplay {
void InteractionSystem::interact(Runtime& runtime, Scenes& scenes, Object& player, Point p, bool use, const ViewState& view,
    Contact& contact) {
    auto* input = player.getComponent<Components::Interactor>();
    auto* body = player.getComponent<Components::PlayerBody>();
    if (!input || !body) return;
    for (auto i : targets_) {
        auto* obj = scenes.object(runtime, i);
        if (!obj || !obj->active()) continue;
        auto* obstacle = obj->getComponent<Components::Obstacle>();
        auto* target = obj->getComponent<Components::Interactive>();
        if (!obstacle || !target) continue;
        auto d = Barrier::from(view.position(*obj), *obstacle).difference(p);
        float tolerance = std::min(target->range, input->radius);
        float halfX = body->radius > 0 ? body->radius : body->width * .5f;
        float halfY = body->radius > 0 ? body->radius : body->height * .5f;
        if (std::abs(d.x) <= halfX + tolerance && std::abs(d.y) <= halfY + tolerance)
            contact.contacts.contact(i, (p - view.position(*obj)).length());
    }
    contact.contacts.resolve(Interactions::Mode(input->mode), [&](int, int next) {
        contact.hint.clear();
        if (next >= 0) contact.hint = "Interact: " + std::string(scenes.object(runtime, next)->name());
    });
    if (use && contact.contacts.selected() >= 0) {
        std::string_view name = scenes.object(runtime, contact.contacts.selected())->name();
        std::printf("Interacted with: %.*s\n", int(name.size()), name.data());
    }
}

Status InteractionSystem::update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, const ViewState& view, MovementState& movement) {
    targets_.clear();
    labels_.clear();
    if (!runtime.mayHaveComponent<Components::Interactor>() || !runtime.mayHaveComponent<Components::PlayerBody>()) {
        contacts_.clear();
        return {};
    }
    if (auto result = targets.each(scenes, runtime, [&](unsigned i, Object&) { targets_.push_back(i); }); !result)
        return result;
    if (targets_.empty()) {
        contacts_.clear();
        return {};
    }
    if (auto result = labels.each(scenes, runtime, [&](unsigned i, Object&) { labels_.push_back(i); }); !result)
        return result;
    unsigned count = 0;
    for (auto& actor : movement.actors) {
        if (!actor.active || actor.paused) continue;
        auto* obj = scenes.object(runtime, actor.index);
        if (!obj || !obj->active() || !obj->getComponent<Components::Interactor>() ||
            !obj->getComponent<Components::PlayerBody>()) continue;
        if (count == contacts_.size()) contacts_.push_back({actor.index, {}, {}});
        auto& contact = contacts_[count++];
        if (contact.index != actor.index) contact = {actor.index, {}, {}};
        interact(runtime, scenes, *obj, actor.position(), keys.forPlayer(actor.player).interacting, view, contact);
    }
    contacts_.resize(count);
    return {};
}

Status InteractionSystem::draw(Runtime& runtime, Scenes& scenes, const ViewState& world, const DialogueState& ui, MovementState& movement) {
    if (labels_.empty() || contacts_.empty()) return {};
    auto v = bounds(runtime, scenes);
    if (v.w < 2 || v.h < 2) return {};
    Canvas canvas(runtime.draw(), v, ui.font);
    for (auto& contact : contacts_) {
        auto* current = movement.find(contact.index);
        if (!current) continue;
        auto& actor = *current;
        if (!actor.active || actor.paused || contact.hint.empty()) continue;
        auto* player = scenes.object(runtime, actor.index);
        if (!player) continue;
        for (unsigned index : labels_) {
            auto* owner = scenes.object(runtime, index);
            auto* label =
                owner && owner->active() ? owner->getComponent<Components::InteractionText>() : nullptr;
            if (!label || (label->player >= 0 && actor.player != label->player)) continue;
            auto& text = contact.hint;
            float unit = v.h / (2 * world.view.halfHeightAt(actor.depth, world.cameraZ, world.fov));
            int size = std::clamp(int(label->size * .1f * unit), 9, 128);
            auto c = world.view.projectAt(world.position(*player) + Point{0, label->offset}, actor.depth,
                                          world.cameraZ, world.fov, v.x, v.y, v.w, v.h);
            canvas.text(int(c.x) - canvas.width(text, size) / 2, int(c.y), text, size, 0);
        }
    }
    if (!canvas.ok) return fail("Interaction text overflow");
    return {};
}
}
