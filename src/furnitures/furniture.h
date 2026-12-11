#pragma once

#include "engine/entity.h"

#include <span>

namespace thiefs_road::scene {

enum class Furnishing { sofa, table, desk, cabinet, bed, counter, stove, fridge, chair };

class Furniture final : public engine::SolidEntity {
public:
    Furniture(Furnishing kind, Rectangle area, Color tint);
    [[nodiscard]] engine::Block collider() const override;
    void draw() const override;

private:
    Furnishing _kind;
    Vector2 _size;
    Color _tint;
};

[[nodiscard]] std::span<const Furniture> furnishings();

}  // namespace thiefs_road::scene
