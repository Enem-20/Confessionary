#pragma once

#include "DialogueSystem.hpp"
#include "MovementSystem.hpp"
#include <Alpha/Engine/Interaction2D.hpp>
#include <cstdio>

namespace Gameplay {
class InteractionSystem {
    using Interactions = Alpha::Engine::Physics::Interaction2D;
    struct Contact {
        MovementSystem::Actor* actor;
        Interactions contacts;
        std::string hint;
    };
    std::vector<Contact> contacts_;
    std::vector<unsigned> labels_;
    std::vector<unsigned> targets_;

    void interact(Runtime& runtime, Scenes& scenes, Object& player, bool use, const ViewSystem& view,
                  Contact& contact) {
        auto* input = player.getComponent<Components::Interactor>();
        auto* body = player.getComponent<Components::PlayerBody>();
        if (!input || !body) return;
        auto p = contact.actor->position();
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

  public:
    static constexpr int order = 30;
    using Dependencies = Uses<ViewSystem, MovementSystem, DialogueSystem>;
    Status start(Runtime& runtime, Scenes& scenes, ViewSystem&, MovementSystem& movement, DialogueSystem&) {
        for (auto& actor : movement.actors) {
            auto* obj = scenes.object(runtime, actor.index);
            if (obj && obj->getComponent<Components::Interactor>()) contacts_.push_back({&actor, {}, {}});
        }
        auto labels =
            scenes.each<Components::InteractionText>(runtime, [&](unsigned i, Object&, auto&) -> Status {
                labels_.push_back(i);
                return {};
            });
        if (!labels) return labels;
        return scenes.each<Components::Interactive, Components::Obstacle>(
            runtime, [&](unsigned i, Object&, auto&, auto&) -> Status {
                targets_.push_back(i);
                return {};
            });
    }
    Status update(Runtime& runtime, Scenes& scenes, float, const Commands& keys, ViewSystem& view,
                  MovementSystem&, DialogueSystem&) {
        if (targets_.empty()) return {};
        for (auto& contact : contacts_) {
            auto& actor = *contact.actor;
            if (!actor.active || actor.paused) continue;
            if (auto* obj = scenes.object(runtime, actor.index))
                interact(runtime, scenes, *obj, keys.forPlayer(actor.player).interacting, view, contact);
        }
        return {};
    }
    Status draw(Runtime& runtime, Scenes& scenes, ViewSystem& world, MovementSystem&, DialogueSystem& ui) {
        if (labels_.empty() || contacts_.empty()) return {};
        auto v = bounds(runtime, scenes);
        if (v.w < 2 || v.h < 2) return {};
        Canvas canvas(runtime.draw(), v, ui.font);
        for (auto& contact : contacts_) {
            auto& actor = *contact.actor;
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
};
}
