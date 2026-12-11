#pragma once

#include "entities/window.h"

#include <array>
#include <span>
#include <vector>

namespace thiefs_road::scene {

inline constexpr int width = 960;
inline constexpr int height = 600;
inline constexpr Vector2 spawn{645, 277};
inline constexpr Vector2 guard_spawn{790, 499};

using engine::Block;

class Level final {
public:
    Level();
    void reset();
    void update_doors(Vector2 player, float seconds);
    void draw_floor() const;
    void draw_objects(float gullwing) const;
    [[nodiscard]] std::span<const Block> blocks() const { return _blocks; }
    [[nodiscard]] std::span<const engine::Aperture> apertures() const { return _apertures; }

private:
    static constexpr std::size_t window_count = 7;
    struct Door {
        Vector2 _hinge;
        float _width;
        float _angle{};
    };
    void update_colliders();
    void add_wall(Rectangle wall);

    std::vector<Block> _blocks;
    std::vector<Rectangle> _walls;
    std::array<Window, window_count> _windows;
    std::array<engine::Aperture, window_count * Window::pane_count> _apertures{};
    std::size_t _static_count{};
    std::array<Door, 2> _doors{{{{612, 382}, 62}, {{461, 624}, 56}}};
};

}  // namespace thiefs_road::scene
