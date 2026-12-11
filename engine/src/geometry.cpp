#include "engine/geometry.h"

#include <raymath.h>

#include <algorithm>
#include <cmath>

namespace thiefs_road::engine {
namespace {

Vector2 local(Vector2 point, const Block& block) {
    const Vector2 offset = Vector2Subtract(point, {block._area.x, block._area.y});
    return block._angle == 0 ? offset : Vector2Rotate(offset, -block._angle);
}

}  // namespace

std::array<Vector2, 4> corners(const Block& block) {
    std::array<Vector2, 4> points{{{}, {block._area.width, 0}, {block._area.width, block._area.height}, {0, block._area.height}}};
    for (Vector2& point : points) {
        point = Vector2Add(Vector2Rotate(point, block._angle), {block._area.x, block._area.y});
    }
    return points;
}

bool overlaps(Vector2 point, float radius, const Block& block) {
    const Vector2 offset = local(point, block);
    return CheckCollisionCircleRec(offset, radius, {0, 0, block._area.width, block._area.height});
}

float trace(Vector2 point, Vector2 direction, float reach, const Block& block) {
    const Vector2 origin = local(point, block);
    const Vector2 ray = block._angle == 0 ? direction : Vector2Rotate(direction, -block._angle);
    float entry = 0;
    float exit = reach;
    const auto slab = [&entry, &exit](float start, float delta, float edge) {
        if (std::abs(delta) < .00001F) {
            return start >= 0 && start <= edge;
        }
        const float first = -start / delta;
        const float second = (edge - start) / delta;
        const auto [low, high] = std::minmax(first, second);
        entry = std::max(entry, low);
        exit = std::min(exit, high);
        return entry <= exit;
    };
    return slab(origin.x, ray.x, block._area.width) && slab(origin.y, ray.y, block._area.height) ? entry : reach;
}

bool clear(Vector2 from, Vector2 to, std::span<const Block> blocks, unsigned layers) {
    const Vector2 offset = Vector2Subtract(to, from);
    const float distance = Vector2Length(offset);
    if (distance < .001F) {
        return true;
    }
    const Vector2 ray = Vector2Scale(offset, 1 / distance);
    return std::ranges::none_of(blocks, [&](const Block& block) {
        return (block._layers & layers) != 0 && trace(from, ray, distance, block) < distance - .1F;
    });
}

Vector2 move(Vector2 point, Vector2 step, float radius, std::span<const Block> blocks) {
    const auto open = [&](Vector2 candidate) {
        return std::ranges::none_of(blocks, [&](const Block& block) { return overlaps(candidate, radius, block); });
    };
    if (const Vector2 horizontal{point.x + step.x, point.y}; open(horizontal)) {
        point.x = horizontal.x;
    }
    if (const Vector2 vertical{point.x, point.y + step.y}; open(vertical)) {
        point.y = vertical.y;
    }
    return point;
}

}  // namespace thiefs_road::engine
