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
        camera_.fovy = settings_.wide_view ? 21.0F : 17.0F;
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

    if (input.x == 0.0F && input.z == 0.0F) {
        return;
    }

    const Vector3 down = Vector3Normalize({camera_.position.x - camera_.target.x, 0.0F,
                                             camera_.position.z - camera_.target.z});
    const Vector3 right{down.z, 0.0F, -down.x};
    const Vector3 direction = Vector3Normalize(
        Vector3Add(Vector3Scale(right, input.x), Vector3Scale(down, input.z)));
    heading_ = std::atan2(direction.x, direction.z) * RAD2DEG;
    const Vector3 step = Vector3Scale(direction, speed * elapsed);

    // Resolve each axis separately so the player can slide along edges.
    const Vector3 along_x{player_.x + step.x, player_.y, player_.z};
    if (scene::can_stand(along_x)) {
        player_.x = along_x.x;
    }
    const Vector3 along_z{player_.x, player_.y, player_.z + step.z};
    if (scene::can_stand(along_z)) {
        player_.z = along_z.z;
    }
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
    scene::draw(player_, heading_);
    EndMode3D();

    DrawText("THIEF'S ROAD", 24, 22, 24, RAYWHITE);
    if (settings_.show_controls) {
        DrawText("WASD  Move   /   ESC  Menu", 24, GetScreenHeight() - 34, 16, LIGHTGRAY);
    }
}

}  // namespace thiefs_road
