#pragma once

#include <raylib.h>

#include <array>
#include <span>

namespace thiefs_road::engine {

enum Layer : unsigned {
    sight = 1U << 0,
    interaction = 1U << 1,
    shadow = 1U << 2,
};

struct Block {
    Rectangle _area;
    unsigned _layers{sight | interaction | shadow};
    float _angle{};
};

[[nodiscard]] Vector2 move(Vector2 point, Vector2 step, float radius, std::span<const Block> blocks);
[[nodiscard]] bool overlaps(Vector2 point, float radius, const Block& block);
[[nodiscard]] float trace(Vector2 point, Vector2 direction, float reach, const Block& block);
[[nodiscard]] bool clear(Vector2 from, Vector2 to, std::span<const Block> blocks, unsigned layers = sight);
[[nodiscard]] std::array<Vector2, 4> corners(const Block& block);

}  // namespace thiefs_road::engine
