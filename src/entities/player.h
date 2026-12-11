#pragma once

#include "engine/entity.h"

namespace thiefs_road::scene {

class Player final : public engine::Entity {
public:
    Player();
    void reset();
    void update(Vector2 input, bool roll, float seconds, int weight, std::span<const engine::Block> blocks);
    void draw() const override;
    void draw(float fall) const;
    [[nodiscard]] Vector2 facing() const;
    [[nodiscard]] float stamina() const { return _stamina; }
    [[nodiscard]] bool rolling() const { return _roll_time > 0; }

private:
    float _direction{-1.570796F};
    float _stride{};
    float _roll_time{};
    float _stamina{1};
};

}  // namespace thiefs_road::scene
