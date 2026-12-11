#pragma once

#include "engine/viewport.h"
#include "entities/player.h"
#include "entities/residents.h"
#include "inventory.h"
#include "lighting.h"
#include "menu.h"
#include "scene.h"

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
    enum class Phase { menu, heist, pause, inventory, extracting, caught, result };
    void reset();
    void update(float seconds, Vector2 mouse);
    void update_heist(float seconds);
    void follow(float blend);
    void draw(Vector2 mouse);
    void draw_hud() const;
    void draw_results(Vector2 mouse) const;
    void finish(bool escaped);

    Menu _menu;
    Settings _settings;
    scene::Level _level;
    scene::Player _player;
    scene::SleepingResident _sleeper;
    scene::WalkingResident _resident{_level.navigation_obstacles()};
    Inventory _bag;
    std::optional<engine::Viewport> _viewport;
    std::optional<render::Lighting> _lighting;
    Camera2D _camera{{scene::width * .5F, scene::height * .5F}, scene::spawn, 0, 1.15F};
    Phase _phase{Phase::menu};
    std::optional<Item> _target;
    bool _at_car{};
    bool _visible{};
    bool _drop_blocked{};
    bool _doors_open{};
    float _gullwing{};
    float _elapsed{};
    bool _result_menu_selected{};
    bool _caught{};
    int _result_value{};
    int _score{};
};

}  // namespace thiefs_road
