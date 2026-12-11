#include "engine/navigation_grid.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

namespace thiefs_road::engine {

NavigationGrid::NavigationGrid(Rectangle bounds, float cell_size, float clearance, std::span<const Block> obstacles)
    : _bounds(bounds), _cell_size(cell_size),
      _columns(static_cast<int>(std::floor(bounds.width / cell_size))),
      _rows(static_cast<int>(std::floor(bounds.height / cell_size))),
      _walkable(static_cast<std::size_t>(_columns) * _rows) {
    for (int cell = 0; cell < _columns * _rows; ++cell) {
        const Vector2 point = center(cell);
        _walkable[cell] = std::ranges::none_of(obstacles, [&](const Block& obstacle) {
            return overlaps(point, clearance, obstacle);
        });
    }
}

Vector2 NavigationGrid::center(int cell) const {
    return {
        _bounds.x + (cell % _columns + .5F) * _cell_size,
        _bounds.y + (cell / _columns + .5F) * _cell_size,
    };
}

int NavigationGrid::cell_at(Vector2 point, float snap_distance) const {
    const auto x = static_cast<int>(std::floor((point.x - _bounds.x) / _cell_size));
    const auto y = static_cast<int>(std::floor((point.y - _bounds.y) / _cell_size));
    if (walkable(x, y)) return y * _columns + x;

    const int radius = static_cast<int>(std::ceil(snap_distance / _cell_size));
    float best_distance = snap_distance * snap_distance;
    int closest = -1;
    for (int row = std::max(0, y - radius); row <= std::min(_rows - 1, y + radius); ++row) {
        for (int column = std::max(0, x - radius); column <= std::min(_columns - 1, x + radius); ++column) {
            if (!walkable(column, row)) continue;
            const int candidate = row * _columns + column;
            const Vector2 position = center(candidate);
            const float dx = position.x - point.x;
            const float dy = position.y - point.y;
            if (const float distance = dx * dx + dy * dy; distance < best_distance) {
                best_distance = distance;
                closest = candidate;
            }
        }
    }
    return closest;
}

bool NavigationGrid::walkable(int x, int y) const {
    return x >= 0 && x < _columns && y >= 0 && y < _rows && _walkable[y * _columns + x];
}

std::vector<Vector2> NavigationGrid::path(Vector2 from, Vector2 to, float snap_distance) const {
    const int start = cell_at(from, snap_distance);
    const int goal = cell_at(to, snap_distance);
    if (start < 0 || goal < 0) return {};

    const auto estimate = [&](int cell) {
        return std::hypot(float(cell % _columns - goal % _columns), float(cell / _columns - goal / _columns));
    };
    using Candidate = std::pair<float, int>;
    std::priority_queue<Candidate, std::vector<Candidate>, std::greater<>> open;
    std::vector<float> cost(_walkable.size(), std::numeric_limits<float>::infinity());
    std::vector<int> parent(_walkable.size(), -1);
    cost[start] = 0;
    open.emplace(estimate(start), start);

    constexpr int directions[][2]{{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
    while (!open.empty()) {
        const auto [priority, cell] = open.top();
        open.pop();
        if (cell == goal) {
            std::vector<int> cells{goal};
            for (int step = goal; step != start;) {
                step = parent[step];
                cells.push_back(step);
            }
            std::ranges::reverse(cells);

            std::vector<Vector2> route;
            for (std::size_t i = 0; i < cells.size(); ++i) {
                if (i == 0 || i + 1 == cells.size() || cells[i] - cells[i - 1] != cells[i + 1] - cells[i]) {
                    route.push_back(center(cells[i]));
                }
            }
            return route;
        }
        if (priority > cost[cell] + estimate(cell)) continue;

        const int x = cell % _columns;
        const int y = cell / _columns;
        for (const auto& [dx, dy] : directions) {
            const bool diagonal = dx != 0 && dy != 0;
            if (!walkable(x + dx, y + dy) || (diagonal && (!walkable(x + dx, y) || !walkable(x, y + dy)))) continue;

            const int next = (y + dy) * _columns + x + dx;
            const float distance = cost[cell] + (diagonal ? 1.414214F : 1.F);
            if (distance < cost[next]) {
                cost[next] = distance;
                parent[next] = cell;
                open.emplace(distance + estimate(next), next);
            }
        }
    }
    return {};
}

}  // namespace thiefs_road::engine
