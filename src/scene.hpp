#pragma once

#include <raylib.h>

namespace thiefs_road::scene {

inline constexpr float half_width = 10.0F;
inline constexpr float half_depth = 7.0F;
inline constexpr float player_radius = 0.32F;

bool can_stand(Vector3 feet);
enum class DrawPass { color, shadows };

void draw(Vector3 player_feet, float player_heading, DrawPass pass = DrawPass::color);

}  // namespace thiefs_road::scene
