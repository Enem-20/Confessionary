#pragma once

#include <Alpha/Engine/SpriteShadow2D.hpp>
#include <bit>
#include <map>
#include <optional>
#include <tuple>

namespace Gameplay {
class ChurchShadows {
    using Material = Alpha::Engine::Material;
    using Shape = Alpha::Engine::Occluder2D;
    using Mask = Alpha::Engine::SpriteShadow2D;
    using Path = Alpha::Engine::material_storage::Path;
    using Key = std::tuple<Path, Path, unsigned, std::array<unsigned, 5>>;

    struct Caster {
        const Material* material;
        Alpha::Engine::Point2D centre, size;
        unsigned frame;
        bool mirrored;
        std::optional<Shape> fallback;
        bool operator==(const Caster&) const = default;
    };
    std::vector<Caster> current_, previous_;
    std::vector<Shape> shapes_;
    std::map<Key, std::optional<Mask>> masks_;
    std::uint64_t revision_{};

    static Key key(const Material& material, unsigned frame) {
        const auto bits = [](float value) { return std::bit_cast<unsigned>(value); };
        return {material.source, material.texture, frame,
                {bits(material.offsetU), bits(material.offsetV), bits(material.scaleU),
                 bits(material.scaleV), bits(material.a)}};
    }

  public:
    void add(const Material* material, Alpha::Engine::Point2D centre, Alpha::Engine::Point2D size,
             unsigned frame = 0, bool mirrored = false, std::optional<Shape> fallback = {}) {
        if (material) current_.push_back({material, centre, size, frame, mirrored, fallback});
    }

    void update(Alpha::Engine::Runtime& runtime, auto& lights) {
        if (current_.empty() && previous_.empty()) return;
        const auto revision = runtime.assetRevision();
        if (revision == revision_ && current_ == previous_) {
            current_.clear();
            return;
        }
        if (revision != revision_) masks_.clear();
        revision_ = revision;
        shapes_.clear();
        for (const auto& caster : current_) {
            auto [it, inserted] = masks_.try_emplace(key(*caster.material, caster.frame));
            if (inserted) {
                auto mask = Mask::load(runtime.resources(), *caster.material, caster.frame);
                if (mask) it->second = std::move(*mask);
            }
            if (it->second) it->second->place(shapes_, caster.centre, caster.size, caster.mirrored);
            else {
                auto shape = caster.fallback.value_or(Shape{{}, caster.size * .5f});
                shape.centre = shape.centre + caster.centre;
                shapes_.push_back(shape);
            }
        }
        lights.spriteShadows(shapes_);
        previous_.swap(current_);
        current_.clear();
    }
};
}
