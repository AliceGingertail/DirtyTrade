#include "scene.hpp"
#include "draw_primitives.hpp"
#include "entities/player.hpp"
#include "furnitures/furniture.hpp"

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

void draw_walls() {
    slab({-10.4F, -7.4F, 20.8F, 0.4F}, 0, 2.65F, wall);
    slab({-10.4F, -7.0F, 0.4F, 14.0F}, 0, 2.65F, wall);
    slab({10.0F, -7.0F, 0.4F, 14.0F}, 0, 0.24F, wall);
    slab({-10.4F, 7.0F, 20.8F, 0.4F}, 0, 0.24F, wall);
    slab({-10.0F, -7.0F, 20.0F, 0.10F}, 0, 0.23F, base);
    slab({-10.0F, -7.0F, 0.10F, 14.0F}, 0, 0.23F, base);

    box({0, 1.2F, -6.94F}, {1.8F, 2.4F, 0.15F}, dark_wood);
    box({0, 1.2F, -6.85F}, {1.48F, 2.17F, 0.08F}, walnut);
    box({0.52F, 1.02F, -6.76F}, {0.24F, 0.08F, 0.13F}, brass);

    for (float x : {-5.6F, 5.7F}) {
        box({x, 1.68F, -6.94F}, {2.65F, 1.41F, 0.10F}, base);
        box({x, 1.68F, -6.87F}, {2.42F, 1.19F, 0.07F}, {73, 123, 158, 255});
        box({x, 1.68F, -6.81F}, {0.08F, 1.25F, 0.07F}, base);
        box({x, 1.68F, -6.81F}, {2.48F, 0.07F, 0.07F}, base);
        box({x, 1.03F, -6.80F}, {2.72F, 0.09F, 0.24F}, {115, 139, 151, 255});
    }
}

}  // namespace

bool can_stand(Vector3 feet) {
    if (feet.x < -half_width + player_radius || feet.x > half_width - player_radius ||
        feet.z < -half_depth + player_radius || feet.z > half_depth - player_radius) {
        return false;
    }
    return !Furniture::blocks({feet.x, feet.z}, player_radius);
}

void draw(Vector3 player_feet, float player_heading) {
    draw_floor();
    draw_walls();
    Furniture::draw();
    Player::draw(player_feet, player_heading);
}

}  // namespace thiefs_road::scene
