#pragma once

#include "entities/window.h"

#include <array>
#include <numbers>
#include <span>
#include <vector>

namespace thiefs_road::scene {

inline constexpr int width = 960;
inline constexpr int height = 600;
inline constexpr Vector2 spawn{645, 277};
inline constexpr Rectangle bedroom_bed{357, 693, 116, 117};

using engine::Block;

class Level final {
public:
    Level();
    void reset();
    void update_doors(std::span<const Vector2> occupants, float seconds);
    void draw_floor() const;
    void draw_objects(float gullwing) const;
    [[nodiscard]] std::span<const Block> blocks() const { return _blocks; }
    [[nodiscard]] std::span<const engine::Aperture> apertures() const { return _apertures; }
    [[nodiscard]] std::vector<Block> navigation_obstacles() const;

private:
    static constexpr std::size_t window_count = 7;
    struct Door {
        Vector2 _hinge;
        float _width;
        float _open_angle;
        float _angle{};
    };
    [[nodiscard]] static Block door_block(const Door& door, float angle);
    void update_colliders();
    void add_wall(Rectangle wall);

    std::vector<Block> _blocks;
    std::vector<Rectangle> _walls;
    std::array<Window, window_count> _windows;
    std::array<engine::Aperture, window_count * Window::pane_count> _apertures{};
    std::size_t _static_count{};
    std::array<Door, 2> _doors{{
        {{612, 382}, 62, std::numbers::pi_v<float> / 2},
        {{461, 624}, 56, -std::numbers::pi_v<float> / 2},
    }};
};

}  // namespace thiefs_road::scene
