#pragma once

#include "engine/lighting.h"

namespace thiefs_road::render {

class Lighting final {
public:
    Lighting();

    [[nodiscard]] bool ready() const { return _renderer.ready(); }
    void apply() const { _renderer.apply(); }
    [[nodiscard]] static bool lit(Vector2 point, std::span<const engine::Block> blocks,
                                  std::span<const engine::Aperture> windows, bool lamp, bool computer);
    void composite(Camera2D camera, std::span<const engine::Block> blocks, std::span<const engine::Aperture> windows,
                   std::span<const engine::Block> actor_shadows, bool lamp, bool computer);

private:
    engine::Lighting _renderer;
};

}  // namespace thiefs_road::render
