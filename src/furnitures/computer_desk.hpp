#pragma once

#include <raylib.h>

namespace thiefs_road::scene {

struct LocalLight;

struct ComputerDesk {
    Vector3 position;
    float yaw_degrees;

    void draw() const;
    [[nodiscard]] LocalLight monitor_light() const;
    [[nodiscard]] bool blocks(Vector2 center, float radius) const;
    [[nodiscard]] bool blocks_light(Ray ray, float distance) const;
};

}  // namespace thiefs_road::scene
