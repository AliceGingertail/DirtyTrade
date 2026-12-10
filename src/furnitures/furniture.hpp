#pragma once

#include <raylib.h>

namespace thiefs_road {

class Furniture final {
public:
    static void draw();
    [[nodiscard]] static bool blocks(Vector2 position, float radius);
    [[nodiscard]] static bool blocks_light(Vector3 point, Vector3 opening);
};

}  // namespace thiefs_road
