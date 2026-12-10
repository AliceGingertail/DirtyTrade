#pragma once

#include "menu.hpp"
#include "lighting.hpp"
#include "entities/doors.hpp"

#include <raylib.h>

#include <optional>

namespace thiefs_road {

class Game final {
public:
    Game();
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    [[nodiscard]] bool ready() const;
    void frame();

private:
    void update(float elapsed);
    void move(Vector3 step);
    void follow_player(float blend);
    void draw() const;
    void draw_game() const;

    Menu menu_;
    Settings settings_;
    scene::Doors doors_;
    std::optional<render::Lighting> lighting_;
    bool playing_{false};
    bool has_started_{false};
    Vector3 player_{0.0F, 0.0F, 3.5F};
    float heading_{32.0F};
    float roll_remaining_{};
    static constexpr float roll_duration = 0.42F;
    static constexpr Vector3 camera_offset{11.0F, 13.1F, 17.0F};
    Camera3D camera_{
        .up = {0.0F, 1.0F, 0.0F},
        .fovy = 17.0F,
        .projection = CAMERA_ORTHOGRAPHIC,
    };
};

}  // namespace thiefs_road
