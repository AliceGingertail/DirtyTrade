#pragma once

#include <raylib.h>

namespace thiefs_road {

class Player final {
public:
    static void draw(Vector3 feet, float heading);
};

}  // namespace thiefs_road
