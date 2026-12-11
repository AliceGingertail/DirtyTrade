#pragma once

#include "../scene.h"

namespace thiefs_road::scene {

inline constexpr float flashlight_range = 236;
inline constexpr float flashlight_angle = .44F;

class Player final : public engine::Entity {
public:
    Player() : Entity(spawn) {}
    void reset();
    void update(Vector2 input, bool roll, float seconds, int weight, std::span<const Block> blocks);
    void draw() const override;
    void draw(float caught) const;
    [[nodiscard]] Vector2 facing() const;
    [[nodiscard]] float stamina() const { return _stamina; }
    [[nodiscard]] bool rolling() const { return _roll_time > 0; }

private:
    float _direction{-1.570796F};
    float _stride{};
    float _roll_time{};
    float _stamina{1};
};

class Guard final : public engine::Entity {
public:
    Guard() : Entity(guard_spawn) {}
    enum class Mode { patrol, chase, search };
    void reset();
    [[nodiscard]] bool update(float seconds, const Player& player, bool lit, std::span<const Block> blocks);
    [[nodiscard]] bool sees(Vector2 point, std::span<const Block> blocks) const;
    void draw() const override;
    [[nodiscard]] Vector2 torch() const;
    [[nodiscard]] float direction() const { return _direction; }
    [[nodiscard]] Mode mode() const { return _mode; }

private:
    Vector2 _last_seen{};
    float _direction{1.570796F};
    float _search_time{};
    float _awareness{};
    float _stride{};
    std::size_t _waypoint{};
    Mode _mode{Mode::patrol};
};

}  // namespace thiefs_road::scene
