#pragma once

#include <raylib.h>

namespace thiefs_road::render {

inline constexpr float tabletop_thickness = 0.16F;

void table(Rectangle bounds, float height, Color top, Color legs);
void box(Vector3 center, Vector3 size, Color top);
void slab(Rectangle bounds, float bottom, float height, Color color);

}  // namespace thiefs_road::render
