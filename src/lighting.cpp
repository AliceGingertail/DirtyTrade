#include "lighting.h"

#include "scene.h"

#include <array>

namespace thiefs_road::render {
namespace {

std::array<engine::PointLight, 5> fixtures(bool lamp, bool computer) {
    std::array<engine::PointLight, 5> lights{{
        {{577, 236}, {255, 195, 139, 255}, 200, .70F},
        {{486, 448}, {255, 176, 114, 255}, 230, .97F},
        {{927, 447}, {111, 240, 203, 255}, 138, .78F},
        {{510, 718}, {246, 191, 142, 255}, 152, .67F},
        {{865, 720}, {251, 198, 139, 255}, 199, .77F},
    }};
    lights[1]._enabled = lamp;
    lights[2]._enabled = computer;
    return lights;
}

engine::ApertureLight moon(std::span<const engine::Aperture> windows) {
    return {{-.8F, -.6F}, {105, 166, 255, 255}, 228, 1.05F, windows};
}

}  // namespace

Lighting::Lighting() : _renderer(scene::width, scene::height, {96, 106, 133, 255}) {}

bool Lighting::lit(Vector2 point, std::span<const engine::Block> blocks,
                   std::span<const engine::Aperture> windows, bool lamp, bool computer) {
    const auto lights = fixtures(lamp, computer);
    const std::array projected{moon(windows)};
    return engine::Lighting::lit(point, blocks, lights, projected);
}

void Lighting::composite(Camera2D camera, std::span<const engine::Block> blocks, std::span<const engine::Aperture> windows,
                         std::span<const engine::Block> actor_shadows, bool lamp, bool computer) {
    const auto lights = fixtures(lamp, computer);
    const std::array projected{moon(windows)};
    _renderer.render(camera, blocks, lights, projected, actor_shadows);
}

}  // namespace thiefs_road::render
