#pragma once

#include "geometry.h"

#include <numbers>
#include <vector>

namespace thiefs_road::engine {

struct PointLight {
    Vector2 _origin;
    Color _color;
    float _reach;
    float _strength;
    float _heading{};
    float _half_angle{std::numbers::pi_v<float>};
    bool _enabled{true};
};

struct Aperture {
    Vector2 _start;
    Vector2 _end;
    Vector2 _outward;
};

struct ApertureLight {
    Vector2 _direction;
    Color _color;
    float _reach;
    float _strength;
    std::span<const Aperture> _openings;
};

class Lighting final {
public:
    Lighting(int width, int height, Color ambient);
    ~Lighting();
    Lighting(const Lighting&) = delete;
    Lighting& operator=(const Lighting&) = delete;

    [[nodiscard]] bool ready() const;
    [[nodiscard]] static bool lit(Vector2 point, std::span<const Block> blocks,
                                  std::span<const PointLight> lights, std::span<const ApertureLight> projected);
    void render(Camera2D camera, std::span<const Block> blocks, std::span<const PointLight> lights,
                std::span<const ApertureLight> projected, std::span<const Block> extra_shadows = {});
    void apply() const;

private:
    RenderTexture2D _mask;
    Color _ambient;
    std::vector<Block> _occluders;
    std::vector<float> _samples;
};

}  // namespace thiefs_road::engine
