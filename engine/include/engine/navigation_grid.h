#pragma once

#include "geometry.h"

#include <vector>

namespace thiefs_road::engine {

class NavigationGrid final {
public:
    NavigationGrid(Rectangle bounds, float cell_size, float clearance, std::span<const Block> obstacles);

    // Returns turning points on the grid, including the starting and goal cell centers.
    [[nodiscard]] std::vector<Vector2> path(Vector2 from, Vector2 to, float snap_distance = 0) const;

private:
    [[nodiscard]] Vector2 center(int cell) const;
    [[nodiscard]] int cell_at(Vector2 point, float snap_distance) const;
    [[nodiscard]] bool walkable(int x, int y) const;

    Rectangle _bounds;
    float _cell_size;
    int _columns;
    int _rows;
    std::vector<bool> _walkable;
};

}  // namespace thiefs_road::engine
