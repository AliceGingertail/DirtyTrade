#include "furniture.hpp"
#include "../draw_primitives.hpp"
#include "../room_lights.hpp"
#include "../scene.hpp"

#include <raymath.h>

#include <algorithm>
#include <array>

namespace thiefs_road {
namespace {

using render::box;
using render::slab;

constexpr Color walnut{124, 84, 66, 255};
constexpr Color dark_wood{79, 58, 55, 255};
constexpr Color brass{224, 172, 100, 255};
constexpr Color base{38, 48, 65, 255};
constexpr Color fabric{88, 132, 123, 255};
constexpr Color dark_fabric{53, 89, 88, 255};

constexpr Rectangle sofa{-7.7F, -5.7F, 4.7F, 1.9F};
constexpr Rectangle coffee_table{-6.85F, -2.35F, 2.95F, 1.4F};
constexpr Rectangle desk{3.1F, -5.7F, 4.8F, 1.8F};
constexpr Rectangle computer_desk{3.8F, scene::computer_desk_front, 3.8F,
                                  scene::half_depth - scene::computer_desk_front};
constexpr Rectangle chair{4.8F, -3.1F, 1.2F, 1.25F};
constexpr Rectangle shelves{-9.65F, 1.7F, 1.3F, 4.3F};
constexpr Rectangle chest{6.5F, 1.1F, 2.1F, 1.55F};
constexpr float lamp_base_radius = 0.28F;
constexpr Rectangle lamp_base{
    scene::floor_lamp.position.x - lamp_base_radius, scene::floor_lamp.position.z - lamp_base_radius,
    2 * lamp_base_radius, 2 * lamp_base_radius,
};
constexpr std::array furniture{sofa, coffee_table, desk, computer_desk, chair, shelves, chest, lamp_base};

constexpr BoundingBox light_bounds(Rectangle footprint, float bottom, float top) {
    return {{footprint.x, bottom, footprint.y},
            {footprint.x + footprint.width, top, footprint.y + footprint.height}};
}

constexpr std::array occluders{
    light_bounds(sofa, 0.13F, 0.75F),
    light_bounds({sofa.x, sofa.y, sofa.width, 0.43F}, 0.75F, 1.22F),
    light_bounds(coffee_table, 0.47F, 0.63F),
    light_bounds(desk, 0.97F, 1.13F),
    light_bounds(computer_desk, 0.97F, 1.13F),
    light_bounds({6.65F, -5.54F, 1.03F, 1.47F}, 0.18F, 0.97F),
    light_bounds(chair, 0.47F, 0.63F),
    light_bounds({chair.x, chair.y + chair.height - 0.16F, chair.width, 0.15F}, 0.63F, 1.35F),
    light_bounds(shelves, 0.11F, 2.29F),
    light_bounds(chest, 0.08F, 0.93F),
};

void table(Rectangle bounds, float height, Color color) {
    constexpr float leg = 0.18F;
    constexpr float inset = 0.14F;
    const float right = bounds.x + bounds.width - inset - leg;
    const float back = bounds.y + bounds.height - inset - leg;
    for (float x : {bounds.x + inset, right}) {
        for (float z : {bounds.y + inset, back}) {
            slab({x, z, leg, leg}, 0, height, dark_wood);
        }
    }
    slab(bounds, height - 0.16F, 0.16F, color);
}

}  // namespace

bool Furniture::blocks(Vector2 position, float radius) {
    return std::ranges::any_of(furniture, [position, radius](Rectangle footprint) {
        return CheckCollisionCircleRec(position, radius, footprint);
    });
}

bool Furniture::blocks_light(Vector3 point, Vector3 opening) {
    const Vector3 delta = Vector3Subtract(opening, point);
    const float distance = Vector3Length(delta);
    const Ray ray{point, Vector3Scale(delta, 1.0F / distance)};
    return std::ranges::any_of(occluders, [&](BoundingBox bounds) {
        const RayCollision hit = GetRayCollisionBox(ray, bounds);
        return hit.hit && hit.distance < distance;
    });
}

void Furniture::draw() {
    slab(sofa, 0.13F, 0.42F, dark_fabric);
    slab({sofa.x, sofa.y, sofa.width, 0.43F}, 0.33F, 0.89F, fabric);
    for (float x : {sofa.x, sofa.x + sofa.width - 0.42F}) {
        slab({x, sofa.y + 0.42F, 0.42F, sofa.height - 0.42F}, 0.40F, 0.47F, fabric);
    }
    for (float x : {-7.24F, -5.97F, -4.70F}) {
        slab({x, -5.23F, 1.22F, 1.34F}, 0.52F, 0.23F, fabric);
    }
    box({-6.75F, 0.83F, -4.86F}, {0.62F, 0.19F, 0.55F}, {167, 107, 90, 255});

    table(coffee_table, 0.63F, walnut);
    box({-5.77F, 0.67F, -1.78F}, {0.57F, 0.08F, 0.39F}, {171, 114, 88, 255});
    DrawCylinder({-4.91F, 0.63F, -1.81F}, 0.11F, 0.08F, 0.17F, 12, brass);

    table(desk, 1.13F, walnut);
    slab({6.65F, -5.54F, 1.03F, 1.47F}, 0.18F, 0.79F, dark_wood);
    for (float y : {0.35F, 0.61F, 0.86F}) {
        box({7.16F, y, -4.05F}, {0.89F, 0.20F, 0.10F}, walnut);
        box({7.16F, y, -3.98F}, {0.30F, 0.055F, 0.10F}, brass);
    }
    box({5.83F, 1.18F, -4.57F}, {0.78F, 0.08F, 0.45F}, {196, 177, 144, 255});
    const Vector3 lamp = scene::desk_lamp.position;
    DrawCylinder({lamp.x, 1.13F, lamp.z}, 0.26F, 0.29F, 0.09F, 18, base);
    DrawCylinder({lamp.x, 1.22F, lamp.z}, 0.055F, 0.055F, 0.53F, 12, brass);
    DrawCylinder({lamp.x, 1.60F, lamp.z}, 0.21F, 0.37F, 0.34F, 18, {238, 174, 94, 255});

    table(computer_desk, 1.13F, walnut);
    const float tower_z = computer_desk.y + 0.97F;
    box({6.78F, 0.49F, tower_z}, {0.52F, 0.97F, 0.77F}, base);
    box({6.78F, 0.67F, tower_z - 0.395F}, {0.13F, 0.045F, 0.018F}, {112, 225, 251, 255});

    const Vector3 screen = scene::monitor.position;
    box({screen.x, 1.19F, screen.z + 0.14F}, {0.55F, 0.12F, 0.44F}, base);
    box({screen.x, 1.43F, screen.z + 0.27F}, {0.17F, 0.42F, 0.15F}, base);
    box({screen.x, screen.y, screen.z + 0.14F}, {1.21F, 0.72F, 0.24F}, base);
    box(screen, {1.04F, 0.55F, 0.06F}, {76, 182, 223, 255});
    for (int line = 0; line < 3; ++line) {
        box({screen.x + 0.12F, screen.y + 0.12F - line * 0.11F, screen.z - 0.04F},
            {0.55F - line * 0.1F, 0.031F, 0.012F}, {148, 224, 242, 255});
    }
    const float keyboard_z = computer_desk.y + 0.53F;
    box({screen.x, 1.17F, keyboard_z}, {0.96F, 0.08F, 0.36F}, base);
    for (float offset : {-0.08F, 0.01F, 0.10F}) {
        box({screen.x, 1.215F, keyboard_z + offset}, {0.82F, 0.016F, 0.045F}, {107, 145, 162, 255});
    }
    box({screen.x - 0.75F, 1.18F, keyboard_z + 0.04F}, {0.19F, 0.10F, 0.26F}, base);

    const Vector3 standing = scene::floor_lamp.position;
    DrawCylinder({standing.x, 0, standing.z}, 0.26F, lamp_base_radius, 0.09F, 18, base);
    DrawCylinder({standing.x, 0.09F, standing.z}, 0.045F, 0.045F, 1.94F, 12, brass);
    DrawCylinder({standing.x, 1.92F, standing.z}, 0.28F, 0.51F, 0.45F, 18, {247, 181, 99, 255});
    table(chair, 0.63F, dark_fabric);
    slab({chair.x, chair.y + chair.height - 0.16F, chair.width, 0.15F}, 0.63F, 0.72F, fabric);

    slab({shelves.x, shelves.y, 0.16F, shelves.height}, 0.11F, 2.16F, dark_wood);
    for (float z : {shelves.y, shelves.y + shelves.height - 0.16F}) {
        slab({shelves.x, z, shelves.width, 0.16F}, 0.11F, 2.18F, walnut);
    }
    for (float y : {0.18F, 0.85F, 1.52F, 2.19F}) {
        slab(shelves, y, 0.14F, walnut);
    }
    constexpr std::array book_colors{
        Color{150, 88, 76, 255}, Color{96, 142, 128, 255}, Color{183, 142, 88, 255},
    };
    for (int row = 0; row < 3; ++row) {
        for (int book = 0; book < 8; ++book) {
            const float height = 0.35F + 0.08F * ((book + row) % 3);
            box({-8.93F, 0.32F + row * 0.67F + height / 2,
                 shelves.y + 0.5F + row * 0.34F + book * 0.28F},
                {0.68F, height, 0.22F}, book_colors[(row * 2 + book) % book_colors.size()]);
        }
    }

    slab(chest, 0.08F, 0.72F, dark_wood);
    slab(chest, 0.80F, 0.13F, walnut);
    for (float x : {6.81F, 8.29F}) {
        box({x, 0.49F, 2.66F}, {0.12F, 0.74F, 0.07F}, brass);
    }
    box({7.55F, 0.53F, 2.70F}, {0.29F, 0.21F, 0.09F}, brass);
}

}  // namespace thiefs_road
