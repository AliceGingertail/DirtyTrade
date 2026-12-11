#include "engine/lighting.h"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>

namespace thiefs_road::engine {
namespace {

struct Ray {
    Vector2 _origin;
    Vector2 _forward;
    float _hit;
    float _strength;
};

bool casts_shadow(const Block& block) { return (block._layers & shadow) != 0; }

float nearest(Vector2 origin, Vector2 forward, float reach, std::span<const Block> blocks) {
    for (const auto& block : blocks) {
        if (casts_shadow(block)) {
            const float hit = trace(origin, forward, reach, block);
            if (hit > 0 || !overlaps(origin, 0, block)) reach = hit;
        }
    }
    return reach;
}

void vertex(const Ray& ray, float reach, float fraction, Color color, float fade_start) {
    const float distance = std::min(reach * fraction, ray._hit);
    const float value = std::min(1.F, (1 - distance / reach) / (1 - fade_start));
    const auto alpha = static_cast<unsigned char>(255 * std::clamp(ray._strength * value * value, 0.F, 1.F));
    rlColor4ub(color.r, color.g, color.b, alpha);
    rlVertex2f(ray._origin.x + distance * ray._forward.x, ray._origin.y + distance * ray._forward.y);
}

void ribbon(const Ray& a, const Ray& b, float reach, Color color, float fade_start = 0) {
    constexpr float rings[]{0, .28F, .55F, .78F, 1};
    for (std::size_t ring = 1; ring < std::size(rings); ++ring) {
        const float fraction = rings[ring - 1];
        const float next = rings[ring];
        rlCheckRenderBatchLimit(6);
        rlBegin(RL_TRIANGLES);
        vertex(a, reach, fraction, color, fade_start);
        vertex(b, reach, next, color, fade_start);
        vertex(a, reach, next, color, fade_start);
        vertex(a, reach, fraction, color, fade_start);
        vertex(b, reach, fraction, color, fade_start);
        vertex(b, reach, next, color, fade_start);
        rlEnd();
    }
}

void radial(const PointLight& light, std::span<const Block> blocks, std::vector<float>& samples) {
    samples.clear();
    constexpr int sample_count = 64;
    const float half_angle = light._half_angle;
    for (int i = 0; i <= sample_count; ++i) {
        samples.push_back(-half_angle + 2 * half_angle * i / sample_count);
    }
    for (const auto& block : blocks) {
        for (const Vector2 corner : corners(block)) {
            const Vector2 offset = Vector2Subtract(corner, light._origin);
            if (Vector2LengthSqr(offset) > light._reach * light._reach) continue;
            const float edge = std::remainder(std::atan2(offset.y, offset.x) - light._heading, 2 * PI);
            for (float epsilon : {-.0003F, .0003F}) {
                if (std::abs(edge + epsilon) < half_angle) samples.push_back(edge + epsilon);
            }
        }
    }
    std::ranges::sort(samples);
    const auto sample = [&](float angle) -> Ray {
        const Vector2 direction = Vector2Rotate({1, 0}, angle + light._heading);
        const float strength = half_angle >= PI ? light._strength :
            light._strength * std::clamp((1 - std::abs(angle) / half_angle) * 4, 0.F, 1.F);
        return {light._origin, direction, nearest(light._origin, direction, light._reach, blocks), strength};
    };
    Ray earlier = sample(samples.front());
    for (std::size_t i = 1; i < samples.size(); ++i) {
        const Ray current = sample(samples[i]);
        ribbon(earlier, current, light._reach, light._color);
        earlier = current;
    }
}

float signed_depth(const Aperture& opening, Vector2 point) {
    return Vector2DotProduct(Vector2Subtract(point, opening._start), opening._outward);
}

float along_opening(const Aperture& opening, Vector2 point) {
    const Vector2 span = Vector2Subtract(opening._end, opening._start);
    return Vector2DotProduct(Vector2Subtract(point, opening._start), span) / Vector2LengthSqr(span);
}

bool open_to_sky(Vector2 point, Vector2 direction, std::span<const Block> blocks) {
    constexpr float unbounded = std::numeric_limits<float>::infinity();
    const Vector2 upstream = Vector2Negate(direction);
    return std::ranges::none_of(blocks, [&](const Block& block) {
        return casts_shadow(block) && trace(point, upstream, unbounded, block) < unbounded;
    });
}

void project(const ApertureLight& light, const Aperture& opening, Vector2 direction,
             std::span<const Block> blocks, std::vector<float>& samples) {
    const float incidence = Vector2DotProduct(direction, opening._outward);
    if (incidence >= -.001F) return;

    samples.clear();
    for (int i = 0; i <= 8; ++i) samples.push_back(i / 8.F);
    for (const auto& block : blocks) {
        for (const Vector2 corner : corners(block)) {
            const float distance = signed_depth(opening, corner) / incidence;
            if (distance > light._reach) continue;
            const Vector2 intercept = Vector2Subtract(corner, Vector2Scale(direction, distance));
            const float edge = along_opening(opening, intercept);
            for (float epsilon : {-.002F, .002F}) {
                if (edge + epsilon > 0 && edge + epsilon < 1) samples.push_back(edge + epsilon);
            }
        }
    }
    std::ranges::sort(samples);
    const auto sample = [&](float fraction) -> Ray {
        const Vector2 entry = Vector2Lerp(opening._start, opening._end, fraction);
        const float edge = std::min(fraction, 1 - fraction);
        const float strength = light._strength * std::min(1.F, edge * 6);
        const float hit = open_to_sky(entry, direction, blocks) ? nearest(entry, direction, light._reach, blocks) : 0.F;
        return {entry, direction, hit, strength};
    };
    Ray earlier = sample(samples.front());
    for (std::size_t i = 1; i < samples.size(); ++i) {
        const Ray current = sample(samples[i]);
        ribbon(earlier, current, light._reach, light._color, .25F);
        earlier = current;
    }
}

bool reaches(Vector2 point, const ApertureLight& light, const Aperture& opening, Vector2 direction) {
    const float incidence = Vector2DotProduct(direction, opening._outward);
    if (incidence >= -.001F) return false;
    const float distance = signed_depth(opening, point) / incidence;
    if (distance <= 0 || distance >= light._reach * .64F) return false;
    const Vector2 entry = Vector2Subtract(point, Vector2Scale(direction, distance));
    const float fraction = along_opening(opening, entry);
    return fraction > 0 && fraction < 1;
}

}  // namespace

Lighting::Lighting(int width, int height, Color ambient)
    : _mask(LoadRenderTexture(width, height)), _ambient(ambient) {
    _occluders.reserve(48);
    _samples.reserve(512);
}

Lighting::~Lighting() { if (ready()) UnloadRenderTexture(_mask); }

bool Lighting::ready() const { return IsRenderTextureValid(_mask); }

bool Lighting::lit(Vector2 point, std::span<const Block> blocks,
                   std::span<const PointLight> lights, std::span<const ApertureLight> projected) {
    for (const auto& light : lights) {
        const Vector2 offset = Vector2Subtract(point, light._origin);
        const float distance = Vector2Length(offset);
        if (!light._enabled || distance >= light._reach * .57F) continue;
        if (distance < .001F) return true;
        if (light._half_angle < PI &&
            std::abs(std::remainder(std::atan2(offset.y, offset.x) - light._heading, 2 * PI)) >= light._half_angle) continue;
        if (nearest(light._origin, Vector2Scale(offset, 1 / distance), distance, blocks) >= distance - .1F) return true;
    }
    for (const auto& light : projected) {
        const Vector2 direction = Vector2Normalize(light._direction);
        const bool inside_beam = std::ranges::any_of(light._openings, [&](const Aperture& opening) {
            return reaches(point, light, opening, direction);
        });
        if (inside_beam && open_to_sky(point, direction, blocks)) return true;
    }
    return false;
}

void Lighting::render(Camera2D camera, std::span<const Block> blocks, std::span<const PointLight> lights,
                      std::span<const ApertureLight> projected, std::span<const Block> extra_shadows) {
    _occluders.clear();
    std::ranges::copy_if(blocks, std::back_inserter(_occluders), casts_shadow);
    std::ranges::copy_if(extra_shadows, std::back_inserter(_occluders), casts_shadow);
    BeginTextureMode(_mask);
    ClearBackground(_ambient);
    BeginMode2D(camera);
    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableBackfaceCulling();
    for (const auto& light : lights) {
        if (light._enabled) radial(light, _occluders, _samples);
    }
    for (const auto& light : projected) {
        const Vector2 direction = Vector2Normalize(light._direction);
        for (const auto& opening : light._openings) project(light, opening, direction, _occluders, _samples);
    }
    EndBlendMode();
    rlEnableBackfaceCulling();
    EndMode2D();
    EndTextureMode();
}

void Lighting::apply() const {
    BeginBlendMode(BLEND_MULTIPLIED);
    DrawTextureRec(_mask.texture, {0, 0, float(_mask.texture.width), -float(_mask.texture.height)}, {0, 0}, WHITE);
    EndBlendMode();
}

}  // namespace thiefs_road::engine
