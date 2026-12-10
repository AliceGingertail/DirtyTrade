#pragma once

#include <raylib.h>

#include <array>
#include <cstddef>

namespace thiefs_road::scene {

class Doors final {
public:
    void update(Vector3 feet, float elapsed);
    void draw() const;
    [[nodiscard]] bool blocks(Vector3 feet) const;
    [[nodiscard]] bool blocks_light(Vector3 point, Vector3 source) const;
    [[nodiscard]] std::size_t revision() const { return revision_; }

private:
    std::array<float, 2> angles_{};
    std::size_t revision_{};
};

}  // namespace thiefs_road::scene
