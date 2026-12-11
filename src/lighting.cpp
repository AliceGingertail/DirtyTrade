#include "lighting.h"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace thiefs_road::render {
namespace {

struct Source {
    Vector2 _origin;
    Color _color;
    float _reach;
    float _strength;
};

constexpr std::array<Source, 5> lamps{{
    {{577, 236}, {255, 195, 139, 255}, 200, .70F},
    {{486, 448}, {255, 176, 114, 255}, 230, .97F},
    {{927, 447}, {111, 240, 203, 255}, 138, .78F},
    {{510, 718}, {246, 191, 142, 255}, 152, .67F},
    {{865, 720}, {251, 198, 139, 255}, 199, .77F},
}};
constexpr std::array<bool, 5> active_lamps(bool lamp, bool pc) { return {true, lamp, pc, true, true}; }

struct Window {
    Vector2 _center;
    float _angle;
};
constexpr Window windows[]{{{324, 727}, -.095F}, {{976, 482}, PI + .095F}};
constexpr float moon_reach = 206;
constexpr float moon_half_width = 8.5F;
constexpr float full_circle = 2 * PI;
constexpr Vector2 unit_x{1, 0};

struct Ray {
    Vector2 _origin;
    Vector2 _forward;
    float _hit;
    float _strength;
};

bool casts_shadow(const scene::Block& block) {
    return block._surface == scene::Surface::wall || block._surface == scene::Surface::furniture;
}

float nearest(Vector2 origin, Vector2 forward, float reach, std::span<const scene::Block> blocks) {
    for (const auto& block : blocks) {
        if (casts_shadow(block) && !scene::overlaps(origin, 0, block)) {
            reach = scene::trace(origin, forward, reach, block);
        }
    }
    return reach;
}

void vertex(const Ray& ray, float reach, float fraction, Color color, float fade) {
    const float distance = std::min(reach * fraction, ray._hit);
    const float value = 1 - distance / reach;
    const auto alpha = static_cast<unsigned char>(255 * std::clamp(ray._strength * value * value * fade, 0.F, 1.F));
    rlColor4ub(color.r, color.g, color.b, alpha);
    rlVertex2f(ray._origin.x + distance * ray._forward.x, ray._origin.y + distance * ray._forward.y);
}

void ribbon(const Ray& a, const Ray& b, float reach, Color color, float fade) {
    constexpr float rings[]{0, .28F, .55F, .78F, 1};
    for (std::size_t ring = 1; ring < std::size(rings); ++ring) {
        const float fraction = rings[ring - 1];
        const float next = rings[ring];
        rlCheckRenderBatchLimit(6);
        rlBegin(RL_TRIANGLES);
        vertex(a, reach, fraction, color, fade);
        vertex(b, reach, next, color, fade);
        vertex(a, reach, next, color, fade);
        vertex(a, reach, fraction, color, fade);
        vertex(b, reach, fraction, color, fade);
        vertex(b, reach, next, color, fade);
        rlEnd();
    }
}

void radial(const Source& source, float heading, float half_angle, std::span<const scene::Block> blocks,
            std::vector<float>& angles) {
    angles.clear();
    constexpr int samples = 64;
    for (int i = 0; i <= samples; ++i) {
        angles.push_back(-half_angle + 2 * half_angle * i / samples);
    }
    for (const auto& block : blocks) {
        for (const Vector2 corner : scene::corners(block)) {
            const Vector2 offset = Vector2Subtract(corner, source._origin);
            if (Vector2LengthSqr(offset) > source._reach * source._reach) continue;
            const float edge = std::remainder(std::atan2(offset.y, offset.x) - heading, full_circle);
            for (float epsilon : {-.0003F, .0003F}) {
                if (std::abs(edge + epsilon) < half_angle) angles.push_back(edge + epsilon);
            }
        }
    }
    std::ranges::sort(angles);
    const auto sample = [&](float angle) -> Ray {
        const Vector2 direction = Vector2Rotate(unit_x, angle + heading);
        const float strength = half_angle == PI ? source._strength :
            source._strength * std::clamp((1 - std::abs(angle) / half_angle) * 4, 0.F, 1.F);
        return {source._origin, direction, nearest(source._origin, direction, source._reach, blocks), strength};
    };
    Ray earlier = sample(angles.front());
    for (std::size_t i = 1; i < angles.size(); ++i) {
        const Ray current = sample(angles[i]);
        ribbon(earlier, current, source._reach, source._color, 1);
        earlier = current;
    }
}

void moonlight(const Window& window, std::span<const scene::Block> blocks) {
    const Vector2 direction = Vector2Rotate(unit_x, window._angle);
    const Vector2 side{-direction.y, direction.x};
    constexpr Color color{77, 151, 255, 255};
    for (float slit : {-20.F, 0.F, 20.F}) {
        Ray earlier{};
        for (int i = 0; i <= 8; ++i) {
            const float width = i * .25F - 1;
            const Vector2 origin = Vector2Add(window._center, Vector2Scale(side, slit + width * moon_half_width));
            const Ray ray{origin, direction, nearest(origin, direction, moon_reach, blocks),
                          .95F * std::clamp((1 - std::abs(width)) * 3, 0.F, 1.F)};
            if (i > 0) ribbon(earlier, ray, moon_reach, color, 1);
            earlier = ray;
        }
    }
}

}  // namespace

Lighting::Lighting() : _mask(LoadRenderTexture(scene::width, scene::height)) {
    _occluders.reserve(48);
    _angles.reserve(512);
}

Lighting::~Lighting() { if (ready()) UnloadRenderTexture(_mask); }

bool Lighting::ready() const { return IsRenderTextureValid(_mask); }

bool Lighting::lit(Vector2 point, std::span<const scene::Block> blocks, bool lamp, bool computer) {
    const auto active = active_lamps(lamp, computer);
    for (std::size_t i = 0; i < lamps.size(); ++i) {
        const auto& light = lamps[i];
        if (active[i] && Vector2Distance(light._origin, point) < light._reach * .57F &&
            scene::clear(light._origin, point, blocks)) return true;
    }
    for (const auto& window : windows) {
        const Vector2 offset = Vector2Rotate(Vector2Subtract(point, window._center), -window._angle);
        const float distance_to_slit = std::min({std::abs(offset.y + 20), std::abs(offset.y), std::abs(offset.y - 20)});
        if (offset.x < 0 || offset.x > moon_reach * .66F || distance_to_slit > moon_half_width) continue;
        const Vector2 origin = Vector2Add(window._center, Vector2Rotate({0, offset.y}, window._angle));
        const Vector2 forward = Vector2Rotate(unit_x, window._angle);
        if (nearest(origin, forward, moon_reach, blocks) >= offset.x) return true;
    }
    return false;
}

void Lighting::composite(Camera2D camera, std::span<const scene::Block> blocks, const scene::Player& player,
                         const scene::Guard& guard, bool lamp, bool computer) {
    _occluders.clear();
    std::ranges::copy_if(blocks, std::back_inserter(_occluders), casts_shadow);
    const Vector2 thief = player.position();
    const Vector2 patrol = guard.position();
    _occluders.push_back({{thief.x - 6, thief.y - 6, 12, 12}, scene::Surface::furniture});
    _occluders.push_back({{patrol.x - 6, patrol.y - 6, 12, 12}, scene::Surface::furniture});

    BeginTextureMode(_mask);
    ClearBackground({96, 106, 133, 255});
    BeginMode2D(camera);
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableBackfaceCulling();
    const auto active = active_lamps(lamp, computer);
    for (std::size_t i = 0; i < lamps.size(); ++i) {
        if (active[i]) radial(lamps[i], 0, PI, _occluders, _angles);
    }
    for (const auto& window : windows) moonlight(window, _occluders);
    const Color torch = guard.mode() == scene::Guard::Mode::chase ? Color{255, 146, 97, 255} : Color{255, 210, 145, 255};
    radial({guard.torch(), torch, scene::flashlight_range, .95F}, guard.direction(), scene::flashlight_angle, _occluders, _angles);
    EndBlendMode();
    rlEnableBackfaceCulling();
    EndMode2D();
    EndTextureMode();
}

void Lighting::apply() const {
    BeginBlendMode(BLEND_MULTIPLIED);
    DrawTextureRec(_mask.texture, {0, 0, float(scene::width), -float(scene::height)}, {0, 0}, WHITE);
    EndBlendMode();
}

}  // namespace thiefs_road::render
