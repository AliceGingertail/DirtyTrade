#include "lighting.h"

#include <algorithm>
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

scene::Block actor_shadow(Vector2 position) {
    return {{position.x - 6, position.y - 6, 12, 12}, engine::shadow};
}

}  // namespace

Lighting::Lighting() : _renderer(scene::width, scene::height, {96, 106, 133, 255}) {}

bool Lighting::lit(Vector2 point, std::span<const scene::Block> blocks,
                   std::span<const engine::Aperture> windows, bool lamp, bool computer) {
    const auto lights = fixtures(lamp, computer);
    const std::array projected{moon(windows)};
    return engine::Lighting::lit(point, blocks, lights, projected);
}

void Lighting::composite(Camera2D camera, std::span<const scene::Block> blocks, std::span<const engine::Aperture> windows,
                         const scene::Player& player, const scene::Guard& guard, bool lamp, bool computer) {
    const auto house = fixtures(lamp, computer);
    std::array<engine::PointLight, house.size() + 1> lights{};
    std::ranges::copy(house, lights.begin());
    const Color torch = guard.mode() == scene::Guard::Mode::chase ? Color{255, 146, 97, 255} : Color{255, 210, 145, 255};
    lights.back() = {guard.torch(), torch, scene::flashlight_range, .95F, guard.direction(), scene::flashlight_angle};
    const std::array projected{moon(windows)};
    const std::array shadows{actor_shadow(player.position()), actor_shadow(guard.position())};
    _renderer.render(camera, blocks, lights, projected, shadows);
}

}  // namespace thiefs_road::render
