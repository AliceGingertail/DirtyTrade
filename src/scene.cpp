#include "scene.hpp"

#include <rlgl.h>

namespace thiefs_road::scene {
namespace {

constexpr Color floor_light{45, 54, 65, 255};
constexpr Color floor_dark{42, 50, 61, 255};
constexpr Color wall{81, 102, 118, 255};
constexpr Color trim{33, 43, 53, 255};
constexpr Color brass{228, 163, 83, 255};

void draw_wall(Vector3 center, Vector3 size) {
    DrawCubeV(center, size, wall);
    DrawCubeWiresV(center, size, trim);
}

}  // namespace

void draw_room() {
    for (int z = -static_cast<int>(half_depth); z < half_depth; ++z) {
        for (int x = -static_cast<int>(half_width); x < half_width; ++x) {
            const Vector3 center{x + 0.5F, 0.0F, z + 0.5F};
            DrawPlane(center, {1.0F, 1.0F}, (x + z) % 2 == 0 ? floor_light : floor_dark);
        }
    }

    draw_wall({0.0F, 0.55F, -half_depth - 0.2F}, {2.0F * half_width + 0.8F, 1.1F, 0.4F});
    draw_wall({-half_width - 0.2F, 0.35F, 0.0F}, {0.4F, 0.7F, 2.0F * half_depth});
    draw_wall({half_width + 0.2F, 0.35F, 0.0F}, {0.4F, 0.7F, 2.0F * half_depth});
    draw_wall({0.0F, 0.07F, half_depth + 0.2F}, {2.0F * half_width + 0.8F, 0.14F, 0.4F});

    DrawCube({0.0F, 0.8F, -half_depth}, 2.1F, 1.6F, 0.16F, trim);
    DrawCube({0.68F, 0.75F, -half_depth + 0.09F}, 0.25F, 0.07F, 0.08F, brass);
}

void draw_player(Vector3 feet, float heading) {
    DrawCylinder({feet.x, 0.012F, feet.z}, 0.46F, 0.46F, 0.01F, 24, trim);

    rlPushMatrix();
    rlTranslatef(feet.x, feet.y, feet.z);
    rlRotatef(heading, 0.0F, 1.0F, 0.0F);
    DrawCylinder({0.0F, 0.0F, 0.0F}, 0.25F, player_radius, 0.78F, 16, {31, 147, 140, 255});
    DrawSphere({0.0F, 0.97F, 0.0F}, 0.23F, {66, 202, 178, 255});
    DrawCube({0.0F, 0.96F, 0.19F}, 0.24F, 0.09F, 0.12F, brass);
    rlPopMatrix();
}

}  // namespace thiefs_road::scene
