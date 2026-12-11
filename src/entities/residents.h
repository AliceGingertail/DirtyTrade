#pragma once

#include "engine/entity.h"
#include "engine/navigation_grid.h"

#include <optional>

namespace thiefs_road::scene {

class SleepingResident final : public engine::Entity {
public:
    SleepingResident();

    void reset();
    void update(float seconds);
    void draw() const override;
    void draw_sleep_hint(Camera2D camera) const;

private:
    float _sleep_clock{};
};

class WalkingResident final : public engine::Entity {
public:
    enum class Attention { routine, scanning, chasing };

    explicit WalkingResident(std::span<const engine::Block> navigation_obstacles);

    void reset();
    [[nodiscard]] bool update(float seconds, std::span<const engine::Block> blocks,
                              std::optional<Vector2> player = std::nullopt);
    [[nodiscard]] Attention attention() const { return _attention; }
    void draw() const override;
    void draw_alert(Camera2D camera) const;

private:
    void update_routine(float seconds, std::span<const engine::Block> blocks);
    void pursue(float seconds, std::span<const engine::Block> blocks);
    void start_scan(float side);
    void scan(float seconds);
    void set_path(Vector2 goal);
    bool follow_path(float speed, float seconds, std::span<const engine::Block> blocks);
    void move_toward(Vector2 goal, float speed, float seconds, std::span<const engine::Block> blocks);

    engine::NavigationGrid _navigation;
    std::vector<Vector2> _path;
    Vector2 _path_goal{};
    Vector2 _last_seen{};
    std::size_t _waypoint{};
    std::size_t _destination{1};
    Attention _attention{Attention::routine};
    float _wait{};
    float _heading{};
    float _stride{};
    float _scan_heading{};
    float _scan_side{};
    float _scan_remaining{};
    float _scan_cooldown{};
    float _memory{};
    float _replan{};
};

}  // namespace thiefs_road::scene
