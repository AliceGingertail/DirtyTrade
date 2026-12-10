#include "scene.hpp"
#include "draw_primitives.hpp"
#include "entities/player.hpp"
#include "furnitures/furniture.hpp"
#include "room_lights.hpp"

#include <algorithm>
#include <array>

namespace thiefs_road::scene {
namespace {

using render::box;
using render::slab;

constexpr Color walnut{124, 84, 66, 255};
constexpr Color dark_wood{79, 58, 55, 255};
constexpr Color brass{224, 172, 100, 255};
constexpr Color wall{81, 102, 117, 255};
constexpr Color base{38, 48, 65, 255};

void draw_floor() {
    box({0, -0.26F, 0}, {20.8F, 0.5F, 14.8F}, base);
    constexpr std::array planks{
        Color{91, 69, 64, 255}, Color{101, 75, 66, 255},
        Color{94, 70, 63, 255}, Color{110, 82, 71, 255},
    };
    for (int row = 0; row < 20; ++row) {
        const float z = -half_depth + row * 0.7F + 0.35F;
        const float offset = (row % 3) * 0.65F;
        for (int column = 0; column <= 8; ++column) {
            const float edge = -half_width + column * 2.5F - offset;
            const float start = std::max(-half_width, edge);
            const float end = std::min(half_width, edge + 2.5F);
            if (end > start) {
                DrawPlane({(start + end) / 2, 0, z}, {end - start - 0.025F, 0.678F},
                          planks[(row * 3 + column * 7) % planks.size()]);
            }
        }
    }

    slab({-8.3F, -4.55F, 6.05F, 5.35F}, 0.003F, 0.02F, {39, 67, 91, 255});
    slab({-8.08F, -4.33F, 5.61F, 4.91F}, 0.024F, 0.006F, {53, 87, 107, 255});
}

void draw_window_wall(const Window& window, float left, float right, DrawPass pass) {
    constexpr float wall_height = 2.65F;
    const float sill = window.center.y - window_half_size.y;
    const float lintel = window.center.y + window_half_size.y;
    const float origin = window.center.x * window.across.x + window.center.z * window.across.z;
    const auto piece = [&](float across, float y, float depth, Vector3 size, Color color) {
        const Vector3 world_size{
            size.x * window.across.x + size.z * window.inward.x,
            size.y,
            size.x * window.across.z + size.z * window.inward.z,
        };
        box(window_point(window, across, y - window.center.y, depth), world_size, color);
    };
    const auto section = [&](float start, float end, float bottom, float top) {
        piece((start + end) / 2, (bottom + top) / 2, -window_depth / 2,
              {end - start, top - bottom, window_depth}, wall);
    };

    section(left - origin, right - origin, 0, sill);
    section(left - origin, right - origin, lintel, wall_height);
    section(left - origin, -window_half_size.x, sill, lintel);
    section(window_half_size.x, right - origin, sill, lintel);

    const float width = 2 * window_half_size.x;
    const float height = 2 * window_half_size.y;
    if (pass == DrawPass::color) {
        piece(0, window.center.y, -window_depth / 2, {width, height, pane_thickness},
              {86, 145, 193, 255});
    }
    for (float side : {-1.0F, 1.0F}) {
        piece(side * window_half_size.x, window.center.y, 0.05F,
              {0.11F, height + 0.17F, 0.15F}, base);
        piece(0, window.center.y + side * window_half_size.y, 0.05F,
              {width + 0.13F, 0.11F, 0.15F}, base);
    }
    piece(0, window.center.y, 0.05F, {window_dividers.x, height, 0.11F}, base);
    piece(0, window.center.y, 0.05F, {width, window_dividers.y, 0.11F}, base);
    piece(0, sill - 0.05F, 0.16F, {width + 0.28F, 0.09F, 0.35F}, {115, 139, 151, 255});
}

void draw_walls(DrawPass pass) {
    draw_window_wall(windows[0], -half_width - window_depth, half_width + window_depth, pass);
    draw_window_wall(windows[1], -half_depth, half_depth, pass);
    slab({10.0F, -7.0F, 0.4F, 14.0F}, 0, 0.24F, wall);
    slab({-10.4F, 7.0F, 20.8F, 0.4F}, 0, 0.24F, wall);
    slab({-10.0F, -7.0F, 20.0F, 0.10F}, 0, 0.23F, base);
    slab({-10.0F, -7.0F, 0.10F, 14.0F}, 0, 0.23F, base);

    box({0, 1.2F, -6.94F}, {1.8F, 2.4F, 0.15F}, dark_wood);
    box({0, 1.2F, -6.85F}, {1.48F, 2.17F, 0.08F}, walnut);
    box({0.52F, 1.02F, -6.76F}, {0.24F, 0.08F, 0.13F}, brass);
}

}  // namespace

bool can_stand(Vector3 feet) {
    if (feet.x < -half_width + player_radius || feet.x > half_width - player_radius ||
        feet.z < -half_depth + player_radius || feet.z > half_depth - player_radius) {
        return false;
    }
    return !Furniture::blocks({feet.x, feet.z}, player_radius);
}

void draw(Vector3 player_feet, float player_heading, DrawPass pass) {
    if (pass == DrawPass::color) {
        draw_floor();
    }
    draw_walls(pass);
    Furniture::draw();
    Player::draw(player_feet, player_heading);
}

}  // namespace thiefs_road::scene
