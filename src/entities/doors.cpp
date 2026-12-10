#include "doors.hpp"
#include "../draw_primitives.hpp"
#include "../room_layout.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>

namespace thiefs_road::scene {
namespace {

constexpr float thickness = 0.10F;
constexpr float clearance = 0.025F;
constexpr float leaf_height = door_height - 0.04F;
constexpr std::array doorways{entry_opening, bedroom_opening};

float leaf_width(Rectangle doorway) {
    return doorway.width - 2 * clearance;
}

Vector3 hinge(Rectangle doorway) {
    return {doorway.x + clearance, 0.015F, doorway.y + doorway.height / 2};
}

Vector3 to_local(Vector3 world, Rectangle doorway, float angle) {
    return Vector3RotateByAxisAngle(Vector3Subtract(world, hinge(doorway)),
                                    {0, 1, 0}, -angle * DEG2RAD);
}

bool blocks_at(Rectangle doorway, float angle, Vector3 feet, float radius) {
    const Vector3 local = to_local(feet, doorway, angle);
    return CheckCollisionCircleRec({local.x, local.z}, radius,
                                   {0, -thickness / 2, leaf_width(doorway), thickness});
}

}  // namespace

void Doors::update(Vector3 feet, float elapsed) {
    constexpr float open_angle = 90.0F;
    constexpr float activation_radius = 2.70F;
    constexpr float degrees_per_second = 450.0F;
    bool moved = false;
    for (std::size_t i = 0; i < doorways.size(); ++i) {
        const Rectangle doorway = doorways[i];
        const Vector2 center{doorway.x + doorway.width / 2, doorway.y + doorway.height / 2};
        const bool nearby = Vector2DistanceSqr(center, {feet.x, feet.z}) <
                            activation_radius * activation_radius;
        const float target = nearby ? open_angle : 0.0F;
        const float max_step = degrees_per_second * elapsed;
        const float next = angles_[i] + std::clamp(target - angles_[i], -max_step, max_step);
        if (next != angles_[i] && !blocks_at(doorway, next, feet, player_radius + 0.02F)) {
            angles_[i] = next;
            moved = true;
        }
    }
    if (moved) {
        ++revision_;
    }
}

bool Doors::blocks(Vector3 feet) const {
    for (std::size_t i = 0; i < doorways.size(); ++i) {
        if (blocks_at(doorways[i], angles_[i], feet, player_radius)) {
            return true;
        }
    }
    return false;
}

bool Doors::blocks_light(Vector3 point, Vector3 source) const {
    const float distance = Vector3Distance(point, source);
    if (distance <= 0.0F) {
        return false;
    }
    for (std::size_t i = 0; i < doorways.size(); ++i) {
        const Rectangle doorway = doorways[i];
        const Vector3 start = to_local(point, doorway, angles_[i]);
        const Vector3 end = to_local(source, doorway, angles_[i]);
        const Ray ray{start, Vector3Normalize(Vector3Subtract(end, start))};
        const BoundingBox bounds{{0, 0, -thickness / 2}, {leaf_width(doorway), leaf_height, thickness / 2}};
        const RayCollision hit = GetRayCollisionBox(ray, bounds);
        if (hit.hit && hit.distance < distance) {
            return true;
        }
    }
    return false;
}

void Doors::draw() const {
    constexpr Color wood{134, 91, 67, 255};
    constexpr Color panel{157, 111, 84, 255};
    constexpr Color brass{224, 172, 100, 255};
    for (std::size_t i = 0; i < doorways.size(); ++i) {
        const Vector3 pivot = hinge(doorways[i]);
        const float width = leaf_width(doorways[i]);
        rlPushMatrix();
        rlTranslatef(pivot.x, pivot.y, pivot.z);
        rlRotatef(angles_[i], 0, 1, 0);
        render::box({width / 2, leaf_height / 2, 0}, {width, leaf_height, thickness}, wood);
        for (float side : {-1.0F, 1.0F}) {
            render::box({width / 2, 1.53F, side * 0.05F}, {width - 0.23F, 0.68F, 0.023F}, panel);
            render::box({width / 2, 0.52F, side * 0.05F}, {width - 0.23F, 0.58F, 0.023F}, panel);
            render::box({width - 0.15F, 1.03F, side * 0.08F}, {0.19F, 0.052F, 0.09F}, brass);
        }
        rlPopMatrix();
    }
}

}  // namespace thiefs_road::scene
