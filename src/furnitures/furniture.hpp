#pragma once

#include <raylib.h>

namespace thiefs_road {

class Furniture final {
public:
    static void draw();
    [[nodiscard]] static bool blocks(Vector2 position, float radius);
};

}  // namespace thiefs_road
