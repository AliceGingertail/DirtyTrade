#pragma once

#include "engine/lighting.h"
#include "entities/actors.h"

namespace thiefs_road::render {

class Lighting final {
public:
    Lighting();

    [[nodiscard]] bool ready() const { return _renderer.ready(); }
    void apply() const { _renderer.apply(); }
    [[nodiscard]] static bool lit(Vector2 point, std::span<const scene::Block> blocks,
                                  std::span<const engine::Aperture> windows, bool lamp, bool computer);
    void composite(Camera2D camera, std::span<const scene::Block> blocks, std::span<const engine::Aperture> windows,
                   const scene::Player& player, const scene::Guard& guard, bool lamp, bool computer);

private:
    engine::Lighting _renderer;
};

}  // namespace thiefs_road::render
