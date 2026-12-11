#pragma once

#include "geometry.h"

namespace thiefs_road::engine {

class Entity {
public:
    explicit Entity(Vector2 position = {}) : _position(position) {}
    virtual ~Entity() = default;
    [[nodiscard]] Vector2 position() const { return _position; }
    virtual void draw() const = 0;

protected:
    Vector2 _position;
};

class SolidEntity : public Entity {
public:
    using Entity::Entity;
    [[nodiscard]] virtual Block collider() const = 0;
};

}  // namespace thiefs_road::engine
