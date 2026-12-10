#include "game.hpp"
#include "scene.hpp"

#include <raymath.h>

#include <algorithm>
#include <cmath>

namespace thiefs_road {

Game::Game() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(960, 600, "Thief's Road");
    SetExitKey(KEY_NULL);
#ifndef __EMSCRIPTEN__
    if (ready()) {
        SetTargetFPS(60);
    }
#endif
}

Game::~Game() {
    if (ready()) {
        CloseWindow();
    }
}

bool Game::ready() const {
    return IsWindowReady();
}

void Game::frame() {
    if (playing_) {
        if (IsKeyPressed(KEY_ESCAPE)) {
            playing_ = false;
            menu_.reset_focus();
        } else {
            update(std::min(GetFrameTime(), 0.05F));
        }
    } else if (menu_.update(settings_)) {
        camera_.fovy = settings_.wide_view ? 20.0F : 16.0F;
        playing_ = true;
        has_started_ = true;
    }
    draw();
}

void Game::update(float elapsed) {
    constexpr float speed = 5.0F;
    const Vector3 input{
        static_cast<float>(IsKeyDown(KEY_D)) - static_cast<float>(IsKeyDown(KEY_A)),
        0.0F,
        static_cast<float>(IsKeyDown(KEY_S)) - static_cast<float>(IsKeyDown(KEY_W)),
    };

    if (input.x != 0.0F || input.z != 0.0F) {
        heading_ = std::atan2(input.x, input.z) * RAD2DEG;
        player_ = Vector3Add(player_, Vector3Scale(Vector3Normalize(input), speed * elapsed));
    }

    constexpr float x_limit = scene::half_width - scene::player_radius;
    constexpr float z_limit = scene::half_depth - scene::player_radius;
    player_.x = std::clamp(player_.x, -x_limit, x_limit);
    player_.z = std::clamp(player_.z, -z_limit, z_limit);
}

void Game::draw() const {
    BeginDrawing();
    ClearBackground({15, 20, 27, 255});
    if (playing_) {
        draw_game();
    } else {
        menu_.draw(settings_, has_started_);
    }
    EndDrawing();
}

void Game::draw_game() const {
    BeginMode3D(camera_);
    scene::draw_room();
    scene::draw_player(player_, heading_);
    EndMode3D();

    DrawText("THIEF'S ROAD", 24, 22, 24, RAYWHITE);
    if (settings_.show_controls) {
        DrawText("WASD  Move   /   ESC  Menu", 24, GetScreenHeight() - 34, 16, LIGHTGRAY);
    }
}

}  // namespace thiefs_road
