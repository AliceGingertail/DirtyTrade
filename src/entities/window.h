#pragma once

#include "engine/entity.h"
#include "engine/lighting.h"

namespace thiefs_road::scene {

class Window final : public engine::SolidEntity {
public:
    static constexpr int pane_count = 3;

    Window(Rectangle frame, Vector2 outward);
    [[nodiscard]] Rectangle frame() const;
    [[nodiscard]] engine::Block collider() const override;
    [[nodiscard]] std::array<engine::Aperture, pane_count> apertures() const;
    void draw() const override;

private:
    [[nodiscard]] Rectangle pane(int number) const;

    Vector2 _size;
    Vector2 _outward;
};

}  // namespace thiefs_road::scene
