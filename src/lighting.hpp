#pragma once

#include <raylib.h>

#include <array>

namespace thiefs_road::render {

class Lighting final {
public:
    Lighting();
    ~Lighting();

    Lighting(const Lighting&) = delete;
    Lighting& operator=(const Lighting&) = delete;

    [[nodiscard]] bool ready() const;
    void draw(Camera3D camera, Vector3 feet, float heading) const;

private:
    struct LampShadow {
        RenderTexture2D map{};
        int matrix_location{-1};
        Vector3 last_feet{};
        float last_heading{};
        bool rendered{};
        bool player_in_range{};
    };

    [[nodiscard]] Matrix draw_shadow_map(RenderTexture2D target, Camera3D camera,
                                         Matrix projection, Vector3 feet, float heading) const;

    Shader depth_{};
    Shader lit_{};
    Shader beams_{};
    RenderTexture2D shadow_map_{};
    mutable std::array<LampShadow, 4> lamp_shadows_{};
    int light_vp_location_{-1};
    int beam_vp_location_{-1};
};

}  // namespace thiefs_road::render
