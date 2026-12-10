#include "game.hpp"
#include "room_lights.hpp"
#include "scene.hpp"

#include <raymath.h>

#include <algorithm>
#include <cmath>

namespace thiefs_road {

Game::Game() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(960, 600, "Thief's Road");
    SetExitKey(KEY_NULL);
    if (ready()) {
        lighting_.emplace();
        if (!lighting_->ready()) {
            lighting_.reset();
        }
#ifndef __EMSCRIPTEN__
        SetTargetFPS(60);
#endif
    }
}

Game::~Game() {
    lighting_.reset();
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
            const float elapsed = std::min(GetFrameTime(), 0.05F);
            doors_.update(player_, elapsed);
            update(elapsed);
            constexpr float follow_rate = 7.0F;
            follow_player(1.0F - std::exp(-follow_rate * elapsed));
        }
    } else if (menu_.update(settings_, lighting_.has_value())) {
        camera_.fovy = settings_.wide_view ? 21.0F : 17.0F;
        if (!has_started_) {
            follow_player(1.0F);
        }
        playing_ = true;
        has_started_ = true;
    }
    draw();
}

void Game::update(float elapsed) {
    if (roll_remaining_ <= 0.0F) {
        const Vector2 input{
            static_cast<float>(IsKeyDown(KEY_D)) - static_cast<float>(IsKeyDown(KEY_A)),
            static_cast<float>(IsKeyDown(KEY_S)) - static_cast<float>(IsKeyDown(KEY_W)),
        };
        const bool moving = input.x != 0.0F || input.y != 0.0F;
        Vector3 direction{};
        if (moving) {
            const Vector3 down = Vector3Normalize({camera_offset.x, 0.0F, camera_offset.z});
            const Vector3 right{down.z, 0.0F, -down.x};
            direction = Vector3Normalize(
                Vector3Add(Vector3Scale(right, input.x), Vector3Scale(down, input.y)));
            heading_ = std::atan2(direction.x, direction.z) * RAD2DEG;
        }

        if (!IsKeyPressed(KEY_SPACE)) {
            constexpr float walk_speed = 5.0F;
            if (moving) {
                move(Vector3Scale(direction, walk_speed * elapsed));
            }
            return;
        }
        roll_remaining_ = roll_duration;
    }

    constexpr float roll_speed = 10.0F;
    const float roll_elapsed = std::min(elapsed, roll_remaining_);
    const float heading = heading_ * DEG2RAD;
    const Vector3 direction{std::sin(heading), 0.0F, std::cos(heading)};
    // Sample the collision path at intervals shorter than the player radius.
    const float distance = roll_speed * roll_elapsed;
    const int steps = std::max(1, static_cast<int>(std::ceil(distance / (scene::player_radius / 2))));
    const Vector3 step = Vector3Scale(direction, distance / steps);
    for (int i = 0; i < steps; ++i) {
        move(step);
    }
    roll_remaining_ -= roll_elapsed;
}

void Game::move(Vector3 step) {
    // Resolve each axis separately so the player can slide along edges.
    const Vector3 along_x{player_.x + step.x, player_.y, player_.z};
    if (scene::can_stand(along_x) && !doors_.blocks(along_x)) {
        player_.x = along_x.x;
    }
    const Vector3 along_z{player_.x, player_.y, player_.z + step.z};
    if (scene::can_stand(along_z) && !doors_.blocks(along_z)) {
        player_.z = along_z.z;
    }
}

void Game::follow_player(float blend) {
    const Vector3 focus{player_.x, player_.y + 0.9F, player_.z};
    camera_.target = Vector3Lerp(camera_.target, focus, blend);
    camera_.position = Vector3Add(camera_.target, camera_offset);
}

void Game::draw() const {
    BeginDrawing();
    ClearBackground({15, 20, 27, 255});
    if (playing_) {
        draw_game();
    } else {
        menu_.draw(settings_, has_started_, lighting_.has_value());
    }
    EndDrawing();
}

void Game::draw_game() const {
    PlayerPose pose{player_, heading_};
    if (roll_remaining_ > 0.0F) {
        pose.roll_progress = 1.0F - roll_remaining_ / roll_duration;
    }
    if (settings_.lighting && lighting_) {
        lighting_->draw(camera_, pose, doors_);
    } else {
        BeginMode3D(camera_);
        scene::draw(camera_, pose, doors_);
        EndMode3D();
    }

    DrawText("THIEF'S ROAD", 24, 22, 24, RAYWHITE);
    const auto exposure = scene::exposure_at(pose, doors_);
    const bool visible = exposure == scene::Exposure::visible;
    const char* status = exposure == scene::Exposure::hidden ? "HIDDEN" :
                         visible ? "VISIBLE" : "IN SHADOW";
    Color status_color = visible ? Color{255, 201, 111, 255} : Color{154, 185, 218, 255};
    if (exposure == scene::Exposure::hidden) {
        status_color = {103, 226, 195, 255};
    }
    const int status_left = GetScreenWidth() - 172;
    DrawRectangle(status_left, 17, 148, 32, {20, 29, 42, 255});
    DrawCircle(status_left + 15, 33, 4.0F, status_color);
    DrawText(status, status_left + 27, 25, 16, status_color);
    if (settings_.show_controls) {
        DrawText("WASD  Move   /   SPACE  Roll   /   ESC  Menu", 24, GetScreenHeight() - 34, 16, LIGHTGRAY);
    }
}

}  // namespace thiefs_road
