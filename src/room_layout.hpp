#pragma once

#include "furnitures/computer_desk.hpp"

#include <array>

namespace thiefs_road::scene {

inline constexpr float half_width = 10.0F;
inline constexpr float half_depth = 7.0F;
inline constexpr float front_edge = 14.0F;
inline constexpr float yard_back = -13.6F;
inline constexpr float yard_half_width = 15.0F;
inline constexpr float yard_front = 19.5F;
inline constexpr float yard_fence_thickness = 0.13F;
inline constexpr float player_radius = 0.32F;

// The desk pivots around the middle of its back edge, flush with the wall.
inline constexpr ComputerDesk computer_desk{{5.70F, 0, half_depth}, 0.0F};

inline constexpr Vector2 bedroom_origin{-half_width, half_depth};
inline constexpr Vector2 kitchen_origin{0, half_depth};
inline constexpr float bedroom_door_x = -5.30F;
inline constexpr float kitchen_door_x = 2.15F;
inline constexpr float bedroom_door_half_width = 0.72F;
inline constexpr float kitchen_door_half_width = 1.20F;
inline constexpr float entry_door_half_width = 0.76F;
inline constexpr float partition_thickness = 0.30F;
inline constexpr float exterior_thickness = 0.40F;
inline constexpr float partition_height = 2.65F;
inline constexpr float door_height = 2.14F;

inline constexpr Rectangle entry_opening{-entry_door_half_width, -half_depth - exterior_thickness,
                                         2 * entry_door_half_width, exterior_thickness};
inline constexpr Rectangle bedroom_opening{bedroom_door_x - bedroom_door_half_width, half_depth,
                                           2 * bedroom_door_half_width, partition_thickness};
inline constexpr Rectangle kitchen_opening{kitchen_door_x - kitchen_door_half_width, half_depth,
                                           2 * kitchen_door_half_width, partition_thickness};
inline constexpr std::array openings{entry_opening, bedroom_opening, kitchen_opening};
inline constexpr Rectangle house_footprint{
    -half_width - exterior_thickness, -half_depth - exterior_thickness,
    2 * (half_width + exterior_thickness), front_edge + half_depth + 2 * exterior_thickness,
};
inline constexpr std::array exterior_walls{
    Rectangle{house_footprint.x, house_footprint.y,
              -entry_door_half_width - house_footprint.x, exterior_thickness},
    Rectangle{entry_door_half_width, house_footprint.y,
              half_width + exterior_thickness - entry_door_half_width, exterior_thickness},
    Rectangle{house_footprint.x, -half_depth, exterior_thickness, front_edge + half_depth},
    Rectangle{half_width, -half_depth, exterior_thickness, front_edge + half_depth},
    Rectangle{house_footprint.x, front_edge, house_footprint.width, exterior_thickness},
};

[[nodiscard]] constexpr bool is_outdoors(Vector3 point) {
    return point.x < house_footprint.x || point.x > house_footprint.x + house_footprint.width ||
           point.z < house_footprint.y || point.z > house_footprint.y + house_footprint.height;
}

inline constexpr std::array partitions{
    Rectangle{-half_width, half_depth, bedroom_opening.x + half_width,
              partition_thickness},
    Rectangle{bedroom_opening.x + bedroom_opening.width, half_depth,
              kitchen_opening.x - bedroom_opening.x - bedroom_opening.width, partition_thickness},
    Rectangle{kitchen_opening.x + kitchen_opening.width, half_depth,
              half_width - kitchen_opening.x - kitchen_opening.width, partition_thickness},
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
