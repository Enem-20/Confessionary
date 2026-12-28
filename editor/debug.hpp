#pragma once

#include <Alpha/Engine/Authoring/DebugDraw.hpp>
#include "components/Light2D.hpp"
#include "components/LightCone.hpp"
#include "components/Velocity.hpp"
#include "movement/PathState.hpp"
#include "rendering/VisionState.hpp"
#include "service/Procession.hpp"

namespace AlphaEditorDebug {
namespace C = Gameplay::Components;
using Draw = Alpha::Engine::Authoring::DebugDraw;
using Point = Gameplay::Point;
using Actor = Gameplay::MovementState::Actor;

inline void outline(Draw& draw, Point origin, std::span<const Point> shape, unsigned color) {
    Point last = shape.back();
    for (auto point : shape) {
        draw.line(origin + last, origin + point, color);
        last = point;
    }
}

inline void bounds(Draw& draw, Gameplay::Object& object, Point position, const Actor* actor,
                   const Alpha::Engine::Rectangle* shape) {
    const auto color = Draw::color(Draw::Bounds);
    auto* art = object.getComponent<C::ChurchSprite>();
    if (actor && art) {
        draw.box(actor->position() + Gameplay::Procession::figureOffset, Gameplay::Procession::figureSize, color);
        return;
    }
    if (!shape) {
        draw.line(position - Point{.08f, 0}, position + Point{.08f, 0}, color);
        draw.line(position - Point{0, .08f}, position + Point{0, .08f}, color);
        return;
    }
    Point size{shape->width, shape->height};
    if (art) size = size + Point{art->dw, art->dh};
    else if (auto* offset = object.getComponent<C::SpriteOffset>()) size = size + Point{offset->dw, offset->dh};
    draw.box(position, size * (1.f / Gameplay::Coordinates::pixelsPerUnit), color,
             -object.transform().rotation.z * .01745329252f);
}

inline void colliders(Draw& draw, Gameplay::Object& object, Point position, const Actor* actor) {
    const auto color = Draw::color(Draw::Colliders);
    if (object.getComponent<C::Boundary>()) {
        static constexpr Point boundary[]{
#include "data/Boundary.inc"
        };
        outline(draw, position, boundary, color);
    }
    if (auto* block = object.getComponent<C::Obstacle>(); block && !object.getComponent<C::RigidBody2D>()) {
        const auto center = position + Point{block->x, block->y};
        const Point size{std::abs(block->width), std::abs(block->height)};
        if (block->capsule) draw.capsule(center, size, color);
        else draw.box(center, size, color);
    }
    if (actor) {
        if (actor->box.x > 0 && actor->box.y > 0) draw.box(actor->position(), actor->box, color);
        else draw.circle(actor->position(), actor->controller.bodyRadius, color);
    }
}

inline void sight(Draw& draw, const Gameplay::ChurchLighting& lights, Point position) {
    const auto& settings = lights.vision;
    auto eye = position + Point{0, settings.eye};
    const auto direction = lights.direction();
    auto radius = std::max(1.f, settings.radius);
    if (draw.enabled(Draw::Vision)) {
        draw.cone(eye, direction, radius, settings.angle * .01745329252f, Draw::color(Draw::Vision));
        draw.circle(eye, settings.near, Draw::color(Draw::Vision));
    }
    if (draw.enabled(Draw::Rays)) {
        float low{}, high = radius;
        for (int i = 0; i < 12; ++i) {
            auto d = (low + high) * .5f;
            if (lights.visible(eye + direction * d)) low = d;
            else high = d;
        }
        auto hit = eye + direction * low;
        draw.line(eye, hit, Draw::color(Draw::Rays));
        draw.circle(hit, .07f, Draw::color(Draw::Rays));
    }
}

inline void lights(Draw& draw, Gameplay::Object& object, Point position, const C::LightingStyle& style,
                   Gameplay::Runtime& runtime, const Gameplay::ViewState& world) {
    const auto color = Draw::color(Draw::Lights);
    if (auto* candle = object.getComponent<C::Candle>(); candle && candle->enabled && candle->brightness > 0)
        draw.circle(position + Point{candle->x, candle->y}, style.candleRadius, color);
    if (auto* light = object.getComponent<C::PointLight>(); light && light->enabled) {
        auto center = position + Point{light->x, light->y};
        draw.circle(center, light->radius, color);
        draw.circle(center, light->innerRadius, color);
    }
    if (auto* window = object.getComponent<C::WindowLight>(); window && window->enabled && window->intensity > 0) {
        auto center = position + Point{window->x, window->y};
        for (unsigned mask = unsigned(std::max(0, window->openingMask)); mask; mask >>= 1) {
            if (mask & 1) {
                draw.box(center + Point{0, window->height * .5f}, {window->width, window->height}, color);
                draw.line(center, center + Point{window->slope * window->drop, -window->drop}, color);
            }
            center.x += window->spacing;
        }
    }
    if (auto* light = object.getComponent<C::Light2D>(); light && light->kind != 4) {
        if (light->kind == 1) outline(draw, position, Gameplay::Clips::polygon, color);
        else draw.circle(position, light->radius, color);
    }
    if (auto* cone = object.getComponent<C::LightCone>()) {
        auto window = runtime.windows().main();
        if (!window) return;
        auto pointer = window->pointer();
        if (!pointer) return;
        auto delta = Point{pointer->x, pointer->y} -
                     world.view.project(position, draw.x(), draw.y(), draw.width(), draw.height());
        float angle = std::atan2(-delta.y, delta.x) + cone->angleOffset * .01745329252f;
        draw.cone(position, {std::cos(angle), std::sin(angle)}, cone->radius, cone->width, color);
    }
}

inline void draw(auto& game, Gameplay::Runtime& runtime, Draw& draw) {
    auto& systems = game.debugSystems();
    auto* world = systems.template debugResource<Gameplay::ViewState>();
    if (!world || world->camera < 0 || draw.width() < 2 || draw.height() < 2) return;
    auto* movement = systems.template debugResource<Gameplay::MovementState>();
    auto* vision = systems.template debugResource<Gameplay::VisionState>();
    auto* service = systems.template debugResource<Gameplay::ServiceState>();
    auto* focus = movement ? movement->focus(world->player) : nullptr;
    const bool inside = service && service->present() && service->service().inside;
    if (inside && movement) focus = service->actor(*movement);
    Gameplay::Scenes& scenes = game.scenes;
    const auto& level = scenes.currentLevel();
    const auto& camera = world->view;
    draw.projection(camera.project({}, draw.x(), draw.y(), draw.width(), draw.height()),
                    {draw.width() / (2 * camera.halfWidth), -draw.height() / (2 * camera.halfHeight)});
    const C::LightingStyle* style{};
    if (draw.enabled(Draw::Lights)) {
        for (unsigned i = 0; i < scenes.objectCount(); ++i) {
            auto* object = scenes.object(runtime, i);
            if (!object || !object->active()) continue;
            auto* candidate = object->getComponent<C::LightingStyle>();
            if (candidate && (!style || style->priority < candidate->priority)) style = candidate;
        }
        if (!style) style = &C::LightingStyle::defaults;
    }
    for (unsigned i = 0; i < scenes.objectCount() && draw.size() < Draw::capacity; ++i) {
        auto* object = scenes.object(runtime, i);
        if (!object || !object->active() || !draw.accepts(object->id())) continue;
        auto position = world->position(*object);
        auto* actor = movement ? movement->find(i) : nullptr;
        if (draw.enabled(Draw::Bounds)) {
            auto* rect = object->getComponent<Alpha::Engine::Rectangle>();
            const auto* placed = i < level.count ? &level.objects[i] : nullptr;
            bounds(draw, *object, position, actor, rect ? rect :
                placed && placed->role == Alpha::Engine::Levels::Role::Rectangle ? &placed->rectangle : nullptr);
        }
        if (draw.enabled(Draw::Colliders)) colliders(draw, *object, position, actor);
        if (style) lights(draw, *object, position, *style, runtime, *world);
        if (actor && actor == focus && vision && (vision->tracking || (service && service->present()))) {
            auto source = inside ? service->booth : actor->position();
            sight(draw, vision->lights, source);
            if (style && style->lantern.intensity > 0)
                draw.circle(source + Point{style->lantern.x, style->lantern.y}, style->lantern.radius, Draw::color(Draw::Lights));
        }
        if (draw.enabled(Draw::Paths)) {
            const auto color = Draw::color(Draw::Paths);
            if (actor) draw.line(actor->position(), actor->position() + actor->controller.velocity, color);
            else if (auto* v = object->getComponent<C::Velocity>())
                draw.line(position, position + Point{v->x, -v->y} * (1.f / Gameplay::Coordinates::pixelsPerUnit), color);
            if (object->getComponent<C::FollowPath>()) outline(draw, {}, Gameplay::Clips::path, color);
        }
    }
    draw.projection({}, {1, 1});
}
}
