#pragma once

#include <raylib.h>

namespace thiefs_road::scene {

inline constexpr float half_width = 10.0F;
inline constexpr float half_depth = 7.0F;
inline constexpr float player_radius = 0.32F;

void draw_room();
void draw_player(Vector3 feet, float heading);

}  // namespace thiefs_road::scene
