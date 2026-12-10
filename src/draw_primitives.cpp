#include "draw_primitives.hpp"

#include <rlgl.h>

#include <initializer_list>

namespace thiefs_road::render {

void box(Vector3 center, Vector3 size, Color top) {
    const float x0 = center.x - size.x / 2;
    const float x1 = center.x + size.x / 2;
    const float y0 = center.y - size.y / 2;
    const float y1 = center.y + size.y / 2;
    const float z0 = center.z - size.z / 2;
    const float z1 = center.z + size.z / 2;

    const auto face = [](Color color, Vector3 a, Vector3 b, Vector3 c, Vector3 d) {
        rlColor4ub(color.r, color.g, color.b, color.a);
        rlVertex3f(a.x, a.y, a.z);
        rlVertex3f(b.x, b.y, b.z);
        rlVertex3f(c.x, c.y, c.z);
        rlVertex3f(d.x, d.y, d.z);
    };
    rlBegin(RL_QUADS);
    face(top, {x0,y1,z0}, {x0,y1,z1}, {x1,y1,z1}, {x1,y1,z0});
    face(ColorBrightness(top, -0.18F), {x0,y0,z1}, {x1,y0,z1}, {x1,y1,z1}, {x0,y1,z1});
    face(ColorBrightness(top, -0.35F), {x1,y0,z1}, {x1,y0,z0}, {x1,y1,z0}, {x1,y1,z1});
    face(ColorBrightness(top, -0.22F), {x0,y0,z0}, {x0,y0,z1}, {x0,y1,z1}, {x0,y1,z0});
    face(ColorBrightness(top, -0.28F), {x1,y0,z0}, {x0,y0,z0}, {x0,y1,z0}, {x1,y1,z0});
    face(ColorBrightness(top, -0.4F), {x0,y0,z0}, {x1,y0,z0}, {x1,y0,z1}, {x0,y0,z1});
    rlEnd();
}

void slab(Rectangle bounds, float bottom, float height, Color color) {
    box({bounds.x + bounds.width / 2, bottom + height / 2, bounds.y + bounds.height / 2},
        {bounds.width, height, bounds.height}, color);
}

void table(Rectangle bounds, float height, Color top, Color legs) {
    constexpr float leg = 0.18F;
    constexpr float inset = 0.14F;
    const float right = bounds.x + bounds.width - inset - leg;
    const float back = bounds.y + bounds.height - inset - leg;
    for (float x : {bounds.x + inset, right}) {
        for (float z : {bounds.y + inset, back}) {
            slab({x, z, leg, leg}, 0, height, legs);
        }
    }
    slab(bounds, height - tabletop_thickness, tabletop_thickness, top);
}

}  // namespace thiefs_road::render
