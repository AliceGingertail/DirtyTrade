#include "computer_desk.hpp"
#include "../draw_primitives.hpp"
#include "../room_lights.hpp"

#include <raymath.h>
#include <rlgl.h>

namespace thiefs_road::scene {
namespace {

constexpr Rectangle footprint{-1.90F, -1.65F, 3.80F, 1.65F};
constexpr float height = 1.13F;
constexpr Vector3 screen{-0.20F, 1.77F, -0.38F};
constexpr Vector3 screen_normal{0, 0, -1};

}  // namespace

LocalLight ComputerDesk::monitor_light() const {
    const Matrix rotation = MatrixRotateY(yaw_degrees * DEG2RAD);
    return {Vector3Add(position, Vector3Transform(screen, rotation)), {0.35F, 0.76F, 1.0F},
            3.9F, 2.6F, Vector3Transform(screen_normal, rotation)};
}

bool ComputerDesk::blocks(Vector2 center, float radius) const {
    const Vector3 offset{center.x - position.x, 0, center.y - position.z};
    const Vector3 local = Vector3Transform(offset, MatrixRotateY(-yaw_degrees * DEG2RAD));
    return CheckCollisionCircleRec({local.x, local.z}, radius, footprint);
}

bool ComputerDesk::blocks_light(Ray ray, float distance) const {
    const Matrix inverse_rotation = MatrixRotateY(-yaw_degrees * DEG2RAD);
    const Ray local{Vector3Transform(Vector3Subtract(ray.position, position), inverse_rotation),
                    Vector3Transform(ray.direction, inverse_rotation)};
    constexpr BoundingBox tabletop{
        {footprint.x, height - render::tabletop_thickness, footprint.y},
        {footprint.x + footprint.width, height, footprint.y + footprint.height},
    };
    const RayCollision hit = GetRayCollisionBox(local, tabletop);
    return hit.hit && hit.distance < distance;
}

void ComputerDesk::draw() const {
    using render::box;
    constexpr Color base{38, 48, 65, 255};
    rlPushMatrix();
    rlTranslatef(position.x, position.y, position.z);
    rlRotatef(yaw_degrees, 0, 1, 0);
    render::table(footprint, height, {124, 84, 66, 255}, {79, 58, 55, 255});
    constexpr float tower_z = -0.68F;
    box({1.08F, 0.49F, tower_z}, {0.52F, 0.97F, 0.77F}, base);
    box({1.08F, 0.67F, tower_z - 0.395F}, {0.13F, 0.045F, 0.018F}, {112, 225, 251, 255});

    box({screen.x, 1.19F, screen.z + 0.14F}, {0.55F, 0.12F, 0.44F}, base);
    box({screen.x, 1.43F, screen.z + 0.27F}, {0.17F, 0.42F, 0.15F}, base);
    box({screen.x, screen.y, screen.z + 0.14F}, {1.21F, 0.72F, 0.24F}, base);
    box(screen, {1.04F, 0.55F, 0.06F}, {76, 182, 223, 255});
    for (int line = 0; line < 3; ++line) {
        box({screen.x + 0.12F, screen.y + 0.12F - line * 0.11F, screen.z - 0.04F},
            {0.55F - line * 0.1F, 0.031F, 0.012F}, {148, 224, 242, 255});
    }
    constexpr float keyboard_z = -1.12F;
    box({screen.x, 1.17F, keyboard_z}, {0.96F, 0.08F, 0.36F}, base);
    for (float offset : {-0.08F, 0.01F, 0.10F}) {
        box({screen.x, 1.215F, keyboard_z + offset}, {0.82F, 0.016F, 0.045F}, {107, 145, 162, 255});
    }
    box({screen.x - 0.75F, 1.18F, keyboard_z + 0.04F}, {0.19F, 0.10F, 0.26F}, base);
    rlPopMatrix();
}

}  // namespace thiefs_road::scene
