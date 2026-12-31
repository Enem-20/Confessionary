#pragma once
// Host-side adapter. Only this project knows the units and gameplay components.
namespace Scene2D {
constexpr double unit = 10;
constexpr Point outline[]{
#include "../src/data/Boundary.inc"
};
void prepare(const Scene& scene, Bake& out) {
    out.tileLimit = 1313 - 64; // Visitor frames, trace markers and bilingual font.
    unsigned players{};
    auto depth = [](const Object& o) {
        auto order = o.field("ChurchSprite", "order");
        return o.component("Obstacle") && order > 0
            ? 100 + (o.y + o.field("ChurchSprite","dy")) / unit - o.field("Obstacle","y") + order * .0001
            : order;
    };
    for (const auto& o : scene.objects) {
        double dx = o.field("ChurchSprite","dx"), dy = o.field("ChurchSprite","dy");
        if (o.component("Boundary"))
            for (Point p : outline) out.boundary.push_back({o.x + unit*p.x, o.y - unit*p.y});
        if (o.component("Obstacle"))
            out.obstacles.push_back({{o.x + dx + unit*o.field("Obstacle","x"), o.y + dy - unit*o.field("Obstacle","y")},
                unit*o.field("Obstacle","width",1), unit*o.field("Obstacle","height",1), bool(o.field("Obstacle","capsule"))});
        if (!o.component("ChurchSprite")) continue;
        double z = depth(o);
        if (!o.component("Obstacle"))
            for (const auto& parent : scene.objects)
                if (parent.id == get(o.data,"parent") && parent.component("Obstacle"))
                    z = depth(parent) + z * .0001;
        Layer layer{o, z, dx, dy, o.field("ChurchSprite","dw"), o.field("ChurchSprite","dh")};
        if (o.component("Movement")) {
            ++players;
            layer.actor = true;
            layer.anchorX = unit * o.field("PlayerBody","offsetX");
            layer.anchorY = -unit * o.field("PlayerBody","offsetY");
            out.radius = unit * o.field("PlayerBody","radius");
        }
        out.layers.push_back(layer);
    }
    require(players == 1 && out.radius > 0 && !out.boundary.empty(), "Church needs one player, a body and a boundary");
}

void finish(const Scene& scene, Bake& out) {
    // Bake candle and booth falloff once, before conversion to the VDP palette.
    struct Light { double x, y, radius, strength; };
    struct Window { double x, y, width, height, drop, intensity; };
    std::vector<Light> lights;
    std::vector<Window> windows;
    for (const auto& o : scene.objects) {
        if (o.component("WindowLight")) {
            auto field = [&](const char* key) { return o.field("WindowLight",key); };
            int mask = pixel(field("openingMask"));
            for (int i=0; i<16; ++i)
                if (mask & (1<<i))
                    windows.push_back({o.x + scene.offsetX + unit*(field("x")+i*field("spacing")),
                        o.y + scene.offsetY - unit*field("y"), unit*field("width"), unit*field("height"),
                        unit*field("drop"),field("intensity")});
        }
        for (const char* type : {"Candle", "PointLight"}) {
            if (!o.component(type)) continue;
            lights.push_back({o.x + scene.offsetX + unit*o.field(type,"x"),
                              o.y + scene.offsetY - unit*o.field(type,"y"),
                              unit*o.field(type,"radius",2.2), o.field(type,"intensity",.82)});
        }
    }
    auto gain = [](double x) { return static_cast<unsigned char>(std::clamp(x, 0., 255.)); };
    for (int y = 0; y < 224; ++y) for (int x = 0; x < 320; ++x) {
        auto& c = out.canvas.pixels[y*320+x];
        if (!c.a) continue;
        double glow = 0;
        for (const auto& l : lights) {
            double dx = l.x-x, dy = l.y-y;
            if (l.radius <= 0) continue;
            double t = std::max(0., 1 - (dx*dx + dy*dy)/(l.radius*l.radius));
            glow += t*t * l.strength;
        }
        double moon = 0;
        for (const auto& w : windows) {
            double dy = y-w.y;
            if (dy < -w.height || dy >= w.drop || w.drop <= 0) continue;
            double t = std::max(0., dy/w.drop);
            double dx = std::abs(x-w.x-t*16);
            double span = w.width*.5 + t*10;
            if (dx < span) moon += w.intensity*(1.-t)*std::min(1.,(span-dx)*.25);
        }
        const double ambient = std::clamp(.58 + y*.004, .66, 1.2);
        c.r = gain(c.r * (ambient + glow*1.12) + glow*72 + moon*42);
        c.g = gain(c.g * (ambient*.95 + glow*.65) + glow*34 + moon*68);
        c.b = gain(c.b * (ambient*1.16 + glow*.25) + glow*7 + moon*119);
    }
    for (auto& frame : out.sprites)
        for (auto& c : frame.pixels)
            c = {gain(c.r*1.65), gain(c.g*1.65), gain(c.b*1.75), c.a};
}
}
