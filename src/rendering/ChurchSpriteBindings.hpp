#pragma once

#include "components/ChurchSprite.hpp"
#include "components/Movement.hpp"
#include "components/Relic.hpp"
#include "ChurchSpriteLayout.hpp"

namespace Gameplay {
class ChurchSpriteBindings {
    using Batch = Alpha::Engine::SpriteBatch2D;
    struct Character {
        unsigned index;
        Batch::Image image;
        float stride{};
        bool left{};
    };
    Scenes::Storage::List<Character, "Movement"> characters_;
    struct RelicImage {
        Object* owner;
        const Components::Relic* component;
        Batch::Image image;
    };
    Scenes::Storage::List<RelicImage, "Relic"> relics_;
    unsigned long long revision_{~0ull};

    static Status refresh(Batch& batch, Batch::Image& image, Object* obj) {
        return batch.refresh(image, obj ? obj->getComponent<Alpha::Engine::Material>() : nullptr);
    }

  public:
    auto& characters() { return characters_; }
    const auto& characters() const { return characters_; }
    Batch::Image relic(bool chalice) const {
        for (auto i = relics_.size(); i; --i) {
            const auto& relic = relics_[i - 1];
            if (relic.component->chalice == chalice && relic.owner->active()) return relic.image;
        }
        return {};
    }
    Batch::Image sheet(unsigned selected = 0) const {
        return selected < characters_.size() ? characters_[selected].image : Batch::Image{};
    }

    Status add(unsigned index, Batch::Image image) {
        if (characters_.size() == characters_.max_size()) return fail("Too many character sprites");
        characters_.push_back({index, image});
        return {};
    }

    Status sync(Runtime& runtime, const Scenes& scenes, Batch& batch, ChurchSpriteLayout& layout) {
        auto revision = runtime.membershipRevision();
        if (!revision) return fail(revision.error());
        if (*revision == revision_) return {};
        relics_.clear();
        auto bind = [&](Batch::Image& image, Object* obj) -> Status {
            if (auto status = refresh(batch, image, obj); !status) return status;
            if (auto* prop = obj ? obj->getComponent<Components::Relic>() : nullptr) {
                if (relics_.size() == relics_.max_size()) return fail("Too many relic sprites");
                relics_.push_back({obj, prop, image});
            }
            return {};
        };
        if (auto status = layout.bind(runtime, scenes, bind); !status) return status;
        for (auto& sprite : characters_) {
            auto* obj = scenes.object(runtime, sprite.index);
            if (obj && (!obj->getComponent<Components::ChurchSprite>() || !obj->getComponent<Components::Movement>()))
                obj = nullptr;
            if (auto status = refresh(batch, sprite.image, obj); !status) return status;
        }
        revision_ = *revision;
        return {};
    }
};
}
