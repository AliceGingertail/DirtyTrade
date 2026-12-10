#include "yard.hpp"
#include "draw_primitives.hpp"
#include "room_layout.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace thiefs_road::scene::yard {
namespace {

using render::box;
using render::slab;

constexpr Color lawn{65, 98, 79, 255};
constexpr Color soil{68, 61, 58, 255};
constexpr Color fence{92, 83, 77, 255};
constexpr Color stone{140, 140, 134, 255};
constexpr Rectangle bench{-5.26F, -12.08F, 2.15F, 0.66F};
constexpr std::array planters{
    Rectangle{-4.72F, -12.87F, 2.88F, 0.78F},
    Rectangle{2.25F, -12.90F, 2.42F, 0.82F},
    Rectangle{3.56F, -8.97F, 1.07F, 1.45F},
    Rectangle{-14.48F, -2.80F, 0.88F, 3.75F},
    Rectangle{13.62F, 5.10F, 0.87F, 3.66F},
    Rectangle{-6.48F, 17.91F, 3.42F, 0.74F},
    Rectangle{4.52F, 17.91F, 3.42F, 0.74F},
};

void draw_fence() {
    constexpr float width = 2 * yard_half_width;
    constexpr float length = yard_front - yard_back;
    for (float z : {yard_back, yard_front - yard_fence_thickness}) {
        slab({-yard_half_width, z, width, yard_fence_thickness}, 0, 0.92F, fence);
        for (int i = 1; i < 16; ++i) {
            box({-yard_half_width + width * i / 16, 0.55F, z + yard_fence_thickness / 2},
                {0.23F, 1.10F, 0.24F}, fence);
        }
    }
    for (float x : {-yard_half_width, yard_half_width - yard_fence_thickness}) {
        slab({x, yard_back, yard_fence_thickness, length}, 0, 0.92F, fence);
        for (int i = 0; i <= 17; ++i) {
            box({x + yard_fence_thickness / 2, 0.55F, yard_back + length * i / 17},
                {0.24F, 1.10F, 0.23F}, fence);
        }
    }
}

void pave(Rectangle path, bool along_x) {
    const float length = along_x ? path.width : path.height;
    const int count = static_cast<int>(std::ceil(length / 0.88F));
    const float step = length / count;
    for (int i = 0; i < count; ++i) {
        const Rectangle tile = along_x
            ? Rectangle{path.x + step * i, path.y, step - 0.028F, path.height}
            : Rectangle{path.x, path.y + step * i, path.width, step - 0.028F};
        const Color paving = (i % 2 == 0) ? stone : Color{125, 130, 126, 255};
        slab(tile, -0.022F, 0.050F, paving);
    }
}

}  // namespace

bool blocks(Vector2 position) {
    if (CheckCollisionCircleRec(position, player_radius, bench)) {
        return true;
    }
    return std::ranges::any_of(planters, [position](Rectangle planter) {
        return CheckCollisionCircleRec(position, player_radius, planter);
    });
}

void draw(bool include_ground) {
    if (include_ground) {
        slab({-yard_half_width, yard_back, 2 * yard_half_width, yard_front - yard_back},
             -0.30F, 0.278F, lawn);
        constexpr float path_outer_x = 12.85F;
        constexpr float path_width = 1.30F;
        constexpr float rear_path = -10.60F;
        constexpr float front_path = 16.0F;
        for (float z : {rear_path, front_path}) {
            pave({-path_outer_x, z, 2 * path_outer_x, path_width}, true);
        }
        for (float x : {-path_outer_x, path_outer_x - path_width}) {
            pave({x, rear_path + path_width, path_width, front_path - rear_path - path_width}, false);
        }
        constexpr float entrance_path = rear_path + path_width;
        for (float x : {-0.77F, 0.02F}) {
            pave({x, entrance_path, 0.75F, -half_depth - entrance_path}, false);
        }
        slab({-2.37F, -12.84F, 4.74F, 2.21F}, -0.022F, 0.05F, stone);
    }

    draw_fence();
    for (const Rectangle planter : planters) {
        slab(planter, 0.02F, 0.35F, fence);
        slab({planter.x + 0.10F, planter.y + 0.10F, planter.width - 0.20F, planter.height - 0.20F},
             0.37F, 0.018F, soil);
        for (int i = 0; i < 4; ++i) {
            const float x = planter.x + planter.width * (i + 1) / 5;
            const float z = planter.y + planter.height * ((i % 2 == 0) ? 0.40F : 0.61F);
            DrawSphereEx({x, 0.47F, z}, 0.25F, 7, 9,
                         (i % 2 == 0) ? Color{71, 123, 80, 255} : Color{94, 146, 98, 255});
        }
    }

    for (float x : {bench.x + 0.21F, bench.x + bench.width - 0.21F}) {
        box({x, 0.28F, bench.y + bench.height / 2}, {0.14F, 0.54F, bench.height}, fence);
    }
    slab(bench, 0.50F, 0.12F, {140, 103, 77, 255});
    slab({bench.x, bench.y, bench.width, 0.11F}, 0.62F, 0.46F, {140, 103, 77, 255});
}

}  // namespace thiefs_road::scene::yard
