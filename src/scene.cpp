#include "scene.hpp"
#include "draw_primitives.hpp"
#include "entities/player.hpp"
#include "entities/doors.hpp"
#include "furnitures/furniture.hpp"
#include "room_lights.hpp"
#include "yard.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace thiefs_road::scene {
namespace {

using render::box;
using render::slab;

constexpr Color walnut{124, 84, 66, 255};
constexpr Color brass{224, 172, 100, 255};
constexpr Color wall{81, 102, 117, 255};
constexpr Color base{38, 48, 65, 255};

void draw_floor() {
    box({0, -0.26F, (front_edge - half_depth) / 2},
        {2 * half_width + 0.8F, 0.5F, front_edge + half_depth + 0.8F}, base);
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

    constexpr std::array bedroom_planks{
        Color{108, 76, 80, 255}, Color{118, 84, 86, 255}, Color{100, 71, 76, 255},
    };
    for (int row = 0; row < 10; ++row) {
        const float z = bedroom_origin.y + (row + 0.5F) * 0.7F;
        for (int column = 0; column < 4; ++column) {
            const float x = bedroom_origin.x + (column + 0.5F) * 2.5F;
            DrawPlane({x, 0, z}, {2.475F, 0.675F}, bedroom_planks[(row + column * 2) % 3]);
        }
    }
    slab(place(Rectangle{2.0F, 1.15F, 5.20F, 4.20F}, bedroom_origin), 0.003F, 0.028F, {76, 59, 91, 255});
    slab(place(Rectangle{2.24F, 1.39F, 4.72F, 3.72F}, bedroom_origin), 0.032F, 0.010F, {105, 78, 111, 255});

    constexpr Color pale_tile{112, 137, 139, 255};
    constexpr Color dark_tile{77, 102, 110, 255};
    for (int z = 0; z < 7; ++z) {
        for (int x = 0; x < 10; ++x) {
            DrawPlane({kitchen_origin.x + x + 0.5F, 0, kitchen_origin.y + z + 0.5F}, {0.974F, 0.974F},
                      (x + z) % 2 == 0 ? pale_tile : dark_tile);
        }
    }
}

void draw_window_wall(const Window& window, float left, float right, DrawPass pass,
                      float opacity, Color body = wall) {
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
        box(window_point(window, across, y - window.center.y, depth), world_size, Fade(color, opacity));
    };
    const auto section = [&](float start, float end, float bottom, float top) {
        piece((start + end) / 2, (bottom + top) / 2, -window_depth / 2,
              {end - start, top - bottom, window_depth}, body);
    };

    section(left - origin, right - origin, 0, sill);
    section(left - origin, right - origin, lintel, wall_height);
    section(left - origin, -window_half_size.x, sill, lintel);
    section(window_half_size.x, right - origin, sill, lintel);

    const float width = 2 * window_half_size.x;
    const float height = 2 * window_half_size.y;
    constexpr Color frame{91, 108, 121, 255};
    constexpr Color glass{86, 145, 193, 255};
    if (pass == DrawPass::color) {
        for (float side : {-1.0F, 1.0F}) {
            piece(side * (window_half_size.x / 2 + window_divider_width / 4),
                  window.center.y, -window_depth / 2,
                  {window_half_size.x - window_divider_width / 2, height, pane_thickness}, glass);
        }
        piece(0.13F, window.center.y - 0.12F, 0.14F, {0.05F, 0.17F, 0.06F}, brass);
    }
    for (float side : {-1.0F, 1.0F}) {
        piece(side * window_half_size.x, window.center.y, 0.05F,
              {0.11F, height + 0.14F, 0.15F}, frame);
        piece(0, window.center.y + side * window_half_size.y, 0.05F,
              {width + 0.13F, 0.11F, 0.15F}, frame);
    }
    piece(0, window.center.y, 0.05F, {window_divider_width, height, 0.11F}, frame);
    piece(0, sill - 0.05F, 0.16F, {width + 0.28F, 0.09F, 0.35F}, {115, 139, 151, 255});
}

float wall_opacity(BoundingBox wall_volume, Vector3 feet, Vector3 toward_camera) {
    const Vector3 across = Vector3Normalize({toward_camera.z, 0, -toward_camera.x});
    constexpr std::array heights{0.25F, 0.88F, 1.51F};
    constexpr std::array widths{-0.18F, 0.0F, 0.18F};
    int blocked = 0;
    // Sample the projected silhouette so a wall behind or beside it stays opaque.
    for (float height : heights) {
        for (float width : widths) {
            const Vector3 point = Vector3Add({feet.x, feet.y + height, feet.z},
                                             Vector3Scale(across, width));
            const RayCollision hit = GetRayCollisionBox({point, toward_camera}, wall_volume);
            blocked += hit.hit && hit.distance > 0.0F;
        }
    }
    return 1.0F - static_cast<float>(blocked) / (heights.size() * widths.size());
}

void draw_walls(DrawPass pass, Vector3 feet, Vector3 toward_camera, bool translucent) {
    const auto draw_group = [&](Rectangle bounds, auto draw_geometry,
                                float bottom = 0.0F, float top = partition_height + 0.06F) {
        const BoundingBox volume{
            {bounds.x, bottom, bounds.y},
            {bounds.x + bounds.width, top, bounds.y + bounds.height},
        };
        const float opacity = pass == DrawPass::shadows ? 1.0F : wall_opacity(volume, feet, toward_camera);
        if (opacity > 0.0F && (opacity < 1.0F) == translucent) {
            draw_geometry(opacity);
        }
    };
    const auto solid_wall = [&](Rectangle bounds, Color body = wall) {
        draw_group(bounds, [&](float opacity) {
            slab(bounds, 0, partition_height, Fade(body, opacity));
            slab(bounds, partition_height, 0.06F, Fade(base, opacity));
        });
    };

    constexpr Rectangle rear_left{-half_width - window_depth, -half_depth - window_depth,
                                   half_width + window_depth - entry_door_half_width, window_depth};
    draw_group(rear_left, [&](float opacity) {
        draw_window_wall(windows[0], rear_left.x, -entry_door_half_width, pass, opacity);
        slab({-half_width, -half_depth, half_width - entry_door_half_width, 0.10F},
             0, 0.23F, Fade(base, opacity));
    });
    solid_wall({entry_door_half_width, -half_depth - window_depth,
                half_width + window_depth - entry_door_half_width, window_depth});
    draw_group({-half_width - window_depth, -half_depth, window_depth, 2 * half_depth},
               [&](float opacity) {
        draw_window_wall(windows[1], -half_depth, half_depth, pass, opacity);
        slab({-half_width, -half_depth, 0.10F, 2 * half_depth}, 0, 0.23F, Fade(base, opacity));
    });

    draw_group({-half_width - window_depth, half_depth, window_depth, front_edge - half_depth},
               [&](float opacity) {
        draw_window_wall(windows[2], half_depth, front_edge, pass, opacity, {109, 93, 116, 255});
    });
    for (const auto& partition : partitions) {
        solid_wall(partition);
    }
    for (const Rectangle opening : openings) {
        draw_group(opening, [&](float opacity) {
            slab(opening, door_height, partition_height - door_height, Fade(wall, opacity));
        }, door_height, partition_height);
        for (float side : {opening.x, opening.x + opening.width}) {
            const float outside = side == opening.x ? -0.16F : 0.0F;
            const Rectangle jamb{side + outside, opening.y - 0.04F, 0.16F, opening.height + 0.08F};
            draw_group(jamb, [&](float opacity) {
                slab(jamb, 0, door_height, Fade(walnut, opacity));
            }, 0, door_height);
        }
        if (pass == DrawPass::color && !translucent) {
            slab(opening, 0.002F, 0.018F, walnut);
        }
    }
    solid_wall({half_width, -half_depth, window_depth, 2 * half_depth});
    solid_wall({half_width, half_depth, window_depth, front_edge - half_depth}, {91, 119, 124, 255});
    solid_wall({-half_width - window_depth, front_edge, half_width + window_depth, window_depth},
               {109, 93, 116, 255});
    solid_wall({0, front_edge, half_width + window_depth, window_depth}, {91, 119, 124, 255});
}

}  // namespace

bool can_stand(Vector3 feet) {
    constexpr float fence_clearance = yard_fence_thickness + player_radius;
    if (std::abs(feet.x) > yard_half_width - fence_clearance ||
        feet.z < yard_back + fence_clearance || feet.z > yard_front - fence_clearance) {
        return false;
    }
    const Vector2 position{feet.x, feet.z};
    const auto touches = [position](Rectangle wall) {
        return CheckCollisionCircleRec(position, player_radius, wall);
    };
    return !std::ranges::any_of(exterior_walls, touches) &&
           !std::ranges::any_of(partitions, touches) &&
           !Furniture::blocks(position, player_radius) && !yard::blocks(position);
}

bool walls_block_light(Vector3 point, Vector3 source) {
    const Vector3 delta = Vector3Subtract(source, point);
    const float distance = Vector3Length(delta);
    const Ray ray{point, Vector3Scale(delta, 1.0F / distance)};
    const auto intersects = [&](Rectangle section, float bottom) {
        const BoundingBox bounds{
            {section.x, bottom, section.y},
            {section.x + section.width, partition_height, section.y + section.height},
        };
        const RayCollision hit = GetRayCollisionBox(ray, bounds);
        return hit.hit && hit.distance < distance;
    };
    const bool crosses_exterior = is_outdoors(point) != is_outdoors(source);
    return (crosses_exterior && std::ranges::any_of(exterior_walls, [&](Rectangle wall) {
        return intersects(wall, 0);
    })) || std::ranges::any_of(partitions, [&](Rectangle partition) {
        return intersects(partition, 0);
    }) || std::ranges::any_of(openings, [&](Rectangle opening) {
        return intersects(opening, door_height);
    });
}

void draw(Camera3D camera, Vector3 player_feet, float player_heading, const Doors& doors, DrawPass pass) {
    const Vector3 toward_camera = Vector3Normalize(Vector3Subtract(camera.position, camera.target));
    if (pass == DrawPass::color) {
        draw_floor();
    } else {
        // The invisible roof shades the yard without obstructing the overhead view.
        slab(house_footprint, partition_height, 0.06F, base);
    }
    yard::draw(pass == DrawPass::color);
    draw_walls(pass, player_feet, toward_camera, false);
    Furniture::draw();
    doors.draw();
    Player::draw(player_feet, player_heading);

    if (pass == DrawPass::color) {
        rlDrawRenderBatchActive();
        rlDisableDepthMask();
        draw_walls(pass, player_feet, toward_camera, true);
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
    }
}

}  // namespace thiefs_road::scene
