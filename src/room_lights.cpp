#include "room_lights.hpp"
#include "furnitures/furniture.hpp"
#include "entities/doors.hpp"
#include "scene.hpp"

#include <raymath.h>

#include <algorithm>
#include <cmath>

namespace thiefs_road::scene {

const std::array<LocalLight, shadow_lamps.size() + 1> local_lights{
    floor_lamp, desk_lamp, bedside_lamp, kitchen_lamp, computer_desk.monitor_light(),
};

namespace {

float electric_light_at(Vector3 position, const Doors& doors) {
    float exposure = 0.0F;
    for (std::size_t i = 0; i < local_lights.size(); ++i) {
        const auto& light = local_lights[i];
        const float distance_squared = Vector3DistanceSqr(position, light.position);
        if (distance_squared >= light.radius * light.radius ||
            walls_block_light(position, light.position) || doors.blocks_light(position, light.position) ||
            (i < shadow_lamps.size() && Furniture::blocks_light(position, light.position))) {
            continue;
        }
        const float falloff = std::max(0.0F, 1.0F - distance_squared / (light.radius * light.radius));
        const Vector3 to_sample = Vector3Subtract(position, light.position);
        const float spread = 1.0F - Vector3LengthSqr(light.facing) +
            std::max(0.0F, Vector3DotProduct(light.facing, to_sample) /
                               std::sqrt(std::max(distance_squared, 0.001F)));
        exposure += light.power * spread * falloff * falloff / (1.0F + 0.35F * distance_squared);
    }
    return exposure;
}

bool inside_aperture(const Window& window, Vector3 opening, float margin) {
    const Vector3 relative = Vector3Subtract(opening, window.center);
    return std::abs(Vector3DotProduct(relative, window.across)) < window_half_size.x - margin &&
           std::abs(relative.y) < window_half_size.y - margin;
}

bool through_window(const Window& window, Vector3 position, const Doors& doors) {
    const float approach = Vector3DotProduct(moon_direction, window.inward);
    const float distance_to_wall = Vector3DotProduct(Vector3Subtract(window.center, position),
                                                    window.inward) / approach;
    if (distance_to_wall <= 0.0F) {
        return false;
    }

    const Vector3 opening = Vector3Add(position, Vector3Scale(moon_direction, distance_to_wall));
    const Vector3 outside = Vector3Subtract(
        Vector3Add(opening, Vector3Scale(moon_direction, -window_depth / approach)),
        pane_ray_offset(window));
    if (!inside_aperture(window, opening, 0.045F) || !inside_aperture(window, outside, 0.0F)) {
        return false;
    }

    const Vector3 frame = Vector3Subtract(
        Vector3Add(opening, Vector3Scale(moon_direction, 0.05F / approach)), window.center);
    if (std::abs(Vector3DotProduct(frame, window.across)) <= window_divider_width / 2) {
        return false;
    }

    return !walls_block_light(position, opening) && !doors.blocks_light(position, opening) &&
           !Furniture::blocks_light(position, opening);
}

bool moonlight_at(Vector3 position, const Doors& doors) {
    if (is_outdoors(position)) {
        constexpr BoundingBox house{
            {house_footprint.x, 0, house_footprint.y},
            {house_footprint.x + house_footprint.width, partition_height + 0.06F,
             house_footprint.y + house_footprint.height},
        };
        return !GetRayCollisionBox({position, Vector3Normalize(moon_direction)}, house).hit;
    }
    return std::ranges::any_of(windows, [&](const Window& window) {
        return through_window(window, position, doors);
    });
}

}  // namespace

Vector3 pane_ray_offset(const Window& window) {
    constexpr float glass_index = 1.52F;
    const Vector3 incoming = Vector3Normalize(Vector3Negate(moon_direction));
    const float normal_component = Vector3DotProduct(incoming, window.inward);
    const Vector3 tangent = Vector3Subtract(incoming, Vector3Scale(window.inward, normal_component));

    // Snell's law scales the tangential component of the unit ray inside glass.
    const Vector3 glass_tangent = Vector3Scale(tangent, 1.0F / glass_index);
    const float glass_normal = std::sqrt(1.0F - Vector3LengthSqr(glass_tangent));
    return Vector3Scale(Vector3Subtract(Vector3Scale(glass_tangent, 1.0F / glass_normal),
                                       Vector3Scale(tangent, 1.0F / normal_component)),
                        pane_thickness);
}

Exposure exposure_at(const PlayerPose& player, const Doors& doors) {
    if (player.roll_progress) {
        return Exposure::hidden;
    }

    const Vector3 feet = player.feet;
    const Vector3 waist{feet.x, feet.y + 0.70F, feet.z};
    const Vector3 shoulders{feet.x, feet.y + 1.33F, feet.z};
    constexpr float visibility_threshold = 0.40F;
    if (electric_light_at(waist, doors) >= visibility_threshold ||
        electric_light_at(shoulders, doors) >= visibility_threshold ||
        moonlight_at(waist, doors) || moonlight_at(shoulders, doors)) {
        return Exposure::visible;
    }
    return Exposure::shadow;
}

}  // namespace thiefs_road::scene
