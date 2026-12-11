#include "game.h"
#include <raymath.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace thiefs_road {
namespace {

constexpr Color ink{10, 15, 25, 255};
constexpr Color paper{232, 240, 240, 255};
constexpr Color muted{151, 174, 193, 255};
constexpr Color accent{103, 226, 195, 255};
constexpr Color alert{255, 193, 160, 255};
constexpr Color border{48, 69, 87, 255};
constexpr Rectangle replay_button{303, 329, 354, 52};
constexpr Rectangle menu_button{303, 389, 354, 44};

void caption(const char* label, int y, int size, Color tint) {
    const int x = (scene::width - MeasureText(label, size)) / 2;
    DrawText(label, x + 1, y + 2, size, ink);
    DrawText(label, x, y, size, tint);
}

void result_button(Rectangle bounds, const char* text, bool focused, Vector2 mouse) {
    const auto hover = CheckCollisionPointRec(mouse, bounds);
    DrawRectangleRec(bounds, hover || focused ? accent : Color{26, 42, 57, 255});
    DrawRectangleLinesEx(bounds, 1, focused ? accent : border);
    DrawText(text, int(bounds.x + (bounds.width - MeasureText(text, 18)) * .5F), int(bounds.y + 15),
             18, hover || focused ? ink : paper);
}

}  // namespace

Game::Game() {
#ifndef __EMSCRIPTEN__
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
#endif
    InitWindow(scene::width, scene::height, "Thief's Road");
    if (!IsWindowReady()) return;
    _viewport.emplace(scene::width, scene::height);
    if (!ready()) return;
    SetExitKey(KEY_NULL);
#ifndef __EMSCRIPTEN__
    SetTargetFPS(60);
#endif
    _lighting.emplace();
    follow(1);
}

Game::~Game() {
    _lighting.reset();
    _viewport.reset();
    if (IsWindowReady()) CloseWindow();
}

bool Game::ready() const { return _viewport && _viewport->ready(); }

void Game::frame() {
#ifndef __EMSCRIPTEN__
    if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
#endif
    const Vector2 mouse = _viewport->to_canvas(GetMousePosition());
    update(std::clamp(GetFrameTime(), 0.F, .04F), mouse);
    draw(mouse);
}

void Game::reset() {
    _level.reset();
    _player.reset();
    _sleeper.reset();
    _resident.reset();
    _bag.reset();
    _target.reset();
    _phase = Phase::heist;
    _at_car = true;
    _visible = false;
    _caught = false;
    _doors_open = false;
    _drop_blocked = false;
    _gullwing = 0;
    _elapsed = 0;
    follow(1);
}

void Game::update(float seconds, Vector2 mouse) {
    const bool escape = IsKeyPressed(KEY_ESCAPE);
    const bool lighting_available = _lighting && _lighting->ready();
    switch (_phase) {
        case Phase::menu:
            if (_menu.update(_settings, lighting_available, mouse)) reset();
            break;
        case Phase::pause:
            if (escape || _menu.update(_settings, lighting_available, mouse)) {
                _phase = Phase::heist;
                follow(1);
            }
            break;
        case Phase::heist:
            if (escape) {
                _menu.reset_focus();
                _phase = Phase::pause;
            } else if (IsKeyPressed(KEY_I) && !_player.rolling()) {
                _drop_blocked = false;
                _phase = Phase::inventory;
            } else {
                update_heist(seconds);
            }
            break;
        case Phase::inventory:
            if (escape || IsKeyPressed(KEY_I)) {
                _phase = Phase::heist;
            } else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN)) {
                _bag.select(IsKeyPressed(KEY_DOWN) ? 1 : -1);
                _drop_blocked = false;
            } else if (IsKeyPressed(KEY_G)) {
                _drop_blocked = !_bag.drop(_player.position(), _player.facing(), _level.blocks());
            }
            break;
        case Phase::extracting:
            _elapsed += seconds;
            if (!_doors_open && _elapsed >= .68F) _doors_open = true;
            if (_doors_open && _gullwing <= 0) finish(true);
            break;
        case Phase::caught:
            _elapsed += seconds;
            if (_elapsed >= .60F) finish(false);
            break;
        case Phase::result: {
            if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN)) {
                _result_menu_selected = !_result_menu_selected;
            }
            const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
            const bool confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
            if (escape || (confirm && _result_menu_selected) || (click && CheckCollisionPointRec(mouse, menu_button))) {
                _phase = Phase::menu;
                _menu.reset_focus();
            } else if (confirm || (click && CheckCollisionPointRec(mouse, replay_button))) {
                reset();
            }
            break;
        }
    }

    if (_phase == Phase::heist || _phase == Phase::extracting) {
        const float target = _phase == Phase::extracting ? (_doors_open ? 0.F : 1.F) : (_doors_open ? 1.F : 0.F);
        _gullwing += std::clamp(target - _gullwing, -seconds / .62F, seconds / .62F);
    }
}

void Game::update_heist(float seconds) {
    const Vector2 input{float(IsKeyDown(KEY_D)) - float(IsKeyDown(KEY_A)),
                        float(IsKeyDown(KEY_S)) - float(IsKeyDown(KEY_W))};
    const std::array occupants{_player.position(), _resident.position()};
    _level.update_doors(occupants, seconds);
    const auto updated_blocks = _level.blocks();
    _player.update(input, IsKeyPressed(KEY_SPACE), seconds, _bag.weight(), updated_blocks);
    _sleeper.update(seconds);
    const Vector2 position = _player.position();
    follow(1 - std::exp(-8 * seconds));
    const std::optional<Vector2> target = _player.rolling() ? std::nullopt : std::optional{position};
    if (_resident.update(seconds, updated_blocks, target)) {
        _phase = Phase::caught;
        _elapsed = 0;
        _target.reset();
        return;
    }
    _visible = !_player.rolling() &&
        render::Lighting::lit(position, updated_blocks, _level.apertures(), _bag.powered(Item::lamp), _bag.powered(Item::computer));
    _at_car = !_player.rolling() && Vector2Distance(position, scene::spawn) <= 51;
    _target = !_player.rolling() && !_at_car ? _bag.nearby(position, updated_blocks) : std::nullopt;
    if (!IsKeyPressed(KEY_E)) return;
    if (_target) {
        _bag.take(*_target);
        _target.reset();
    } else if (_at_car) {
        if (_bag.weight() == 0) {
            _doors_open = !_doors_open;
        } else {
            _phase = Phase::extracting;
            _doors_open = _gullwing >= .99F;
            _elapsed = 0;
        }
    }
}

void Game::follow(float blend) {
    _camera.zoom = _settings._wide_view ? .87F : 1.15F;
    const Vector2 half_view = Vector2Scale(_camera.offset, 1 / _camera.zoom);
    const Vector2 position = _player.position();
    const Vector2 next{
        std::clamp(position.x, 12 + half_view.x, 1288 - half_view.x),
        std::clamp(position.y + 36, 65 + half_view.y, 978 - half_view.y),
    };
    _camera.target = Vector2Lerp(_camera.target, next, blend);
}

void Game::finish(bool escaped) {
    _caught = !escaped;
    _result_value = escaped ? _bag.value() : 0;
    _score += _result_value;
    _phase = Phase::result;
    _result_menu_selected = false;
}

void Game::draw(Vector2 mouse) {
    const bool front = _phase == Phase::menu || _phase == Phase::pause;
    const bool use_lighting = _settings._lighting && _lighting && _lighting->ready();
    if (!front && use_lighting) {
        const auto shadow = [](Vector2 position) -> engine::Block {
            return {{position.x - 6, position.y - 6, 12, 12}, engine::shadow};
        };
        const std::array shadows{shadow(_player.position()), shadow(_resident.position())};
        _lighting->composite(_camera, _level.blocks(), _level.apertures(), shadows,
                             _bag.powered(Item::lamp), _bag.powered(Item::computer));
    }
    _viewport->begin();
    ClearBackground(ink);
    if (front) {
        _menu.draw(_settings, _phase == Phase::pause, _lighting && _lighting->ready(), mouse);
    } else {
        BeginMode2D(_camera);
        _level.draw_floor();
        _level.draw_objects(_gullwing);
        _sleeper.draw();
        _bag.draw_items(_target);
        _resident.draw();
        const float fall = _phase == Phase::caught ? std::clamp(_elapsed / .50F, 0.F, 1.F) : (_caught ? 1.F : 0.F);
        _player.draw(fall);
        EndMode2D();
        if (use_lighting) _lighting->apply();
        _sleeper.draw_sleep_hint(_camera);
        if (_phase == Phase::heist) _resident.draw_alert(_camera);
        if (_phase == Phase::result) {
            draw_results(mouse);
        } else {
            draw_hud();
        }
    }
    _viewport->end();

    BeginDrawing();
    ClearBackground(ink);
    _viewport->present();
    EndDrawing();
}

void Game::draw_hud() const {
    const char* status = TextFormat("%s   /   %d kg   /   LOOT $%d", _visible ? "VISIBLE" : "HIDDEN",
                                    _bag.weight(), _bag.value());
    DrawText(status, 25, 22, 16, ink);
    DrawText(status, 24, 21, 16, _visible ? alert : accent);
    DrawRectangle(24, 47, 152, 7, {27, 46, 61, 255});
    DrawRectangle(24, 47, int(_player.stamina() * 152), 7, accent);
    if (_phase == Phase::inventory) {
        _bag.draw_panel(_drop_blocked);
        return;
    }
    if (_phase == Phase::caught) {
        caption("CAUGHT", 529, 20, alert);
    } else if (_phase == Phase::extracting) {
        caption("EXTRACTING", 529, 20, accent);
    } else if (_at_car) {
        caption(_bag.weight() ? "E   Extract with the loot" : "E   Operate the doors", 529, 20, accent);
    } else if (_target) {
        const auto& item = _bag.get(*_target);
        caption(TextFormat("E   Take %s    %d kg / $%d", item._name, item._kilograms, item._dollars), 529, 20, accent);
    }
    if (_settings._show_controls) {
        DrawText("WASD  Move    SPACE  Roll    E  Interact    I  Inventory    ESC  Pause", 24, 568, 16, muted);
    }
}

void Game::draw_results(Vector2 mouse) const {
    DrawRectangle(0, 0, scene::width, scene::height, Fade(ink, .55F));
    DrawRectangle(275, 163, 410, 295, {13, 23, 35, 255});
    DrawRectangleLines(275, 163, 410, 295, border);
    DrawText(_caught ? "CAUGHT" : "EXTRACTED", 303, 196, 39, _caught ? alert : paper);
    DrawText(TextFormat("Loot recovered: $%d", _result_value), 303, 256, 19, muted);
    DrawText(TextFormat("Session score: $%d", _score), 303, 283, 19, muted);
    result_button(replay_button, "New run", !_result_menu_selected, mouse);
    result_button(menu_button, "Main menu", _result_menu_selected, mouse);
}

}  // namespace thiefs_road
