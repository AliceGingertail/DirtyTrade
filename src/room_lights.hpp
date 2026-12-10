#pragma once

#include "room_layout.hpp"

#include <array>

namespace thiefs_road::scene {

class Doors;

inline constexpr Vector3 moon_direction{-1.0F, 0.30F, -0.64F};
inline constexpr float window_depth = exterior_thickness;
inline constexpr float pane_thickness = 0.04F;
inline constexpr Vector2 window_half_size{1.25F, 0.84F};
inline constexpr float window_divider_width = 0.10F;

struct Window {
    Vector3 center;
    Vector3 inward;
    Vector3 across;
};

inline constexpr std::array windows{
    Window{{-5.6F, 1.68F, -7.0F}, {0, 0, 1}, {1, 0, 0}},
    Window{{-10.0F, 1.72F, -2.35F}, {1, 0, 0}, {0, 0, 1}},
    Window{{-10.0F, 1.72F, 10.1F}, {1, 0, 0}, {0, 0, 1}},
};

[[nodiscard]] constexpr Vector3 window_point(const Window& window, float across, float up, float depth) {
    return {window.center.x + window.across.x * across + window.inward.x * depth,
            window.center.y + up,
            window.center.z + window.across.z * across + window.inward.z * depth};
}

// Offset of the emerging ray relative to straight travel through the pane.
[[nodiscard]] Vector3 pane_ray_offset(const Window& window);

struct LocalLight {
    Vector3 position;
    Vector3 color;
    float radius;
    float power;
    Vector3 facing{};
};

inline constexpr LocalLight floor_lamp{{-2.6F, 1.88F, -3.25F}, {1.0F, 0.68F, 0.38F}, 6.4F, 3.2F};
inline constexpr LocalLight desk_lamp{{3.9F, 1.57F, -5.04F}, {1.0F, 0.74F, 0.44F}, 5.3F, 3.5F};
inline constexpr Vector3 bedside_lamp_local{8.30F, 1.49F, 1.24F};
inline constexpr Vector3 kitchen_lamp_local{5.20F, 2.30F, 2.55F};
inline constexpr LocalLight bedside_lamp{
    place(bedside_lamp_local, bedroom_origin), {1.0F, 0.63F, 0.44F}, 7.0F, 4.1F,
};
inline constexpr LocalLight kitchen_lamp{
    place(kitchen_lamp_local, kitchen_origin), {0.84F, 0.95F, 1.0F}, 7.0F, 4.5F,
};
inline constexpr std::array shadow_lamps{floor_lamp, desk_lamp, bedside_lamp, kitchen_lamp};
inline constexpr float computer_desk_front = 5.35F;
inline constexpr LocalLight monitor{{5.5F, 1.77F, computer_desk_front + 1.27F}, {0.35F, 0.76F, 1.0F},
                                    3.9F, 2.6F, {0, 0, -1}};
inline constexpr std::array local_lights{floor_lamp, desk_lamp, bedside_lamp, kitchen_lamp, monitor};

enum class Exposure { shadow, visible };

[[nodiscard]] Exposure exposure_at(Vector3 feet, const Doors& doors);

}  // namespace thiefs_road::scene
