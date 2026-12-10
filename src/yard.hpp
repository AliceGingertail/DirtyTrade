#pragma once

#include <raylib.h>

namespace thiefs_road::scene::yard {

void draw(bool include_ground);
[[nodiscard]] bool blocks(Vector2 position);

}  // namespace thiefs_road::scene::yard
