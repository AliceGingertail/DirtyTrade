#pragma once

#include <raylib.h>

namespace thiefs_road::render {

void box(Vector3 center, Vector3 size, Color top);
void slab(Rectangle bounds, float bottom, float height, Color color);

}  // namespace thiefs_road::render
