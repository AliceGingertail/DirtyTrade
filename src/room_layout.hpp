#pragma once

#include <raylib.h>

#include <array>

namespace thiefs_road::scene {

inline constexpr float half_width = 10.0F;
inline constexpr float half_depth = 7.0F;
inline constexpr float front_edge = 14.0F;
inline constexpr float player_radius = 0.32F;

inline constexpr Vector2 bedroom_origin{-half_width, half_depth};
inline constexpr Vector2 kitchen_origin{0, half_depth};
inline constexpr float bedroom_door_x = -5.30F;
inline constexpr float kitchen_door_x = 2.15F;
inline constexpr float door_half_width = 1.20F;
inline constexpr float partition_thickness = 0.30F;
inline constexpr float partition_height = 2.65F;
inline constexpr float door_height = 2.14F;

inline constexpr std::array door_centers{bedroom_door_x, kitchen_door_x};
inline constexpr std::array partitions{
    Rectangle{-half_width, half_depth, bedroom_door_x - door_half_width + half_width,
              partition_thickness},
    Rectangle{bedroom_door_x + door_half_width, half_depth,
              kitchen_door_x - bedroom_door_x - 2 * door_half_width, partition_thickness},
    Rectangle{kitchen_door_x + door_half_width, half_depth,
              half_width - kitchen_door_x - door_half_width, partition_thickness},
    Rectangle{-partition_thickness / 2, half_depth + partition_thickness,
              partition_thickness, front_edge - half_depth - partition_thickness},
};

[[nodiscard]] constexpr Rectangle place(Rectangle local, Vector2 room_origin) {
    return {local.x + room_origin.x, local.y + room_origin.y, local.width, local.height};
}

[[nodiscard]] constexpr Vector3 place(Vector3 local, Vector2 room_origin) {
    return {local.x + room_origin.x, local.y, local.z + room_origin.y};
}

}  // namespace thiefs_road::scene
