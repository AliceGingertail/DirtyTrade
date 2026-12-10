#include "lighting.hpp"
#include "entities/doors.hpp"
#include "room_lights.hpp"
#include "scene.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <string>

#ifdef __EMSCRIPTEN__
#include <emscripten/html5_webgl.h>
#endif

namespace thiefs_road::render {
namespace {

constexpr int shadow_size = 1024;
constexpr int lamp_shadow_size = 512;
constexpr int shadow_unit = 1;
constexpr int first_lamp_unit = 2;
static_assert(scene::local_lights.size() == 5 && scene::shadow_lamps.size() == 4);
static_assert(scene::windows.size() == 3);

#ifdef __EMSCRIPTEN__
constexpr auto vertex_preamble = R"(#version 100
precision highp float;
#define ATTR attribute
#define SEND varying
)";
constexpr auto fragment_preamble = R"(#version 100
#extension GL_OES_standard_derivatives : require
precision highp float;
#define RECEIVE varying
#define OUTPUT gl_FragColor
#define SAMPLE texture2D
)";
#else
constexpr auto vertex_preamble = R"(#version 330
#define ATTR in
#define SEND out
)";
constexpr auto fragment_preamble = R"(#version 330
#define RECEIVE in
#define OUTPUT pixel
#define SAMPLE texture
out vec4 pixel;
)";
#endif

constexpr auto vertex_code = R"(
ATTR vec3 vertexPosition;
ATTR vec4 vertexColor;
ATTR vec2 vertexTexCoord;
uniform mat4 mvp;
SEND vec3 worldPosition;
SEND vec4 surfaceColor;
SEND vec2 apertureUv;

void main() {
    // raylib applies the local primitive transforms before uploading its batch.
    worldPosition = vertexPosition;
    surfaceColor = vertexColor;
    apertureUv = vertexTexCoord;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

constexpr auto depth_code = R"(
void main() {
    // Store depth in two color channels so WebGL can use a standard RGBA target.
    float depth = floor(clamp(gl_FragCoord.z, 0.0, 1.0) * 65025.0);
    float upper = floor(depth / 255.0);
    OUTPUT = vec4(upper, depth - upper * 255.0, 0.0, 255.0) / 255.0;
}
)";

constexpr auto lighting_code = R"(
RECEIVE vec3 worldPosition;
RECEIVE vec4 surfaceColor;
uniform mat4 lightViewProjection;
uniform vec3 lightDirection;
uniform sampler2D shadowMap;
uniform float shadowTexel;
uniform vec2 windowHalfSize;
uniform vec3 windowOrigin[3];
uniform vec4 windowAxes[3];
uniform vec2 paneOffset[3];
uniform float windowDepth;
uniform vec4 localPositionRadius[5];
uniform vec3 localEnergy[5];
uniform vec3 localFacing[5];
uniform mat4 floorLampViewProjection;
uniform mat4 deskLampViewProjection;
uniform sampler2D floorLampShadow;
uniform sampler2D deskLampShadow;
uniform mat4 bedsideLampViewProjection;
uniform mat4 kitchenLampViewProjection;
uniform sampler2D bedsideLampShadow;
uniform sampler2D kitchenLampShadow;
uniform float lampShadowTexel;
uniform vec4 houseBounds;

float windowTransmission() {
    float transmission = 0.0;
    for (int i = 0; i < 3; ++i) {
        vec3 fromWindow = worldPosition - windowOrigin[i];
        vec2 inward = windowAxes[i].xy;
        float distanceToWall = -dot(fromWindow.xz, inward) / dot(lightDirection.xz, inward);
        if (distanceToWall > 0.0) {
            vec3 opening = fromWindow + lightDirection * distanceToWall;
            vec3 outside = opening - lightDirection * (windowDepth / dot(lightDirection.xz, inward));
            vec2 inner = vec2(dot(opening.xz, windowAxes[i].zw), opening.y);
            vec2 outer = vec2(dot(outside.xz, windowAxes[i].zw), outside.y) - paneOffset[i];
            vec2 gap = windowHalfSize - max(abs(inner), abs(outer));
            transmission = max(transmission, smoothstep(0.0, 0.045, min(gap.x, gap.y)));
        }
    }
    return transmission;
}

float visibility(sampler2D depthMap, mat4 viewProjection, vec3 receiver, float texel, float bias) {
    vec4 clip = viewProjection * vec4(receiver, 1.0);
    if (clip.w <= 0.0) {
        return 1.0;
    }
    vec3 uvz = (clip.xyz / clip.w) * 0.5 + 0.5;
    if (uvz.x <= 0.0 || uvz.x >= 1.0 || uvz.y <= 0.0 || uvz.y >= 1.0 ||
        uvz.z <= 0.0 || uvz.z >= 1.0) {
        return 1.0;
    }

    float visible = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            vec2 offset = vec2(float(x), float(y)) * texel;
            vec2 encoded = SAMPLE(depthMap, uvz.xy + offset).rg;
            float depth = dot(encoded, vec2(1.0, 1.0 / 255.0));
            visible += step(uvz.z - bias, depth);
        }
    }
    return visible / 9.0;
}

void main() {
    // The scene uses immediate-mode primitives, so derive a face normal from position.
    vec3 normal = normalize(cross(dFdx(worldPosition), dFdy(worldPosition)));
    float diffuse = max(dot(normal, lightDirection), 0.0);
    vec3 ambient = vec3(0.31, 0.36, 0.50);
    vec3 moonlight = vec3(0.0);
    bool outside = any(lessThanEqual(worldPosition.xz, houseBounds.xy)) ||
                   any(greaterThanEqual(worldPosition.xz, houseBounds.zw));
    float transmission = outside ? 1.0 : windowTransmission();
    if (diffuse > 0.0 && transmission > 0.0) {
        float bias = 0.0015 + 0.0030 * (1.0 - diffuse);
        float lit = visibility(shadowMap, lightViewProjection, worldPosition, shadowTexel, bias);
        moonlight = vec3(1.50, 1.82, 2.30) * diffuse * transmission * lit;
    }

    vec3 electric = vec3(0.0);
    for (int i = 0; i < 5; ++i) {
        vec3 toSource = localPositionRadius[i].xyz - worldPosition;
        float distanceSquared = dot(toSource, toSource);
        float radius = localPositionRadius[i].w;
        float falloff = max(0.0, 1.0 - distanceSquared / (radius * radius));
        float inverseDistance = inversesqrt(max(distanceSquared, 0.001));
        float lightOnFace = max(dot(normal, toSource) * inverseDistance, 0.0);
        vec3 facing = localFacing[i];
        float spread = 1.0 - dot(facing, facing) + max(dot(facing, -toSource) * inverseDistance, 0.0);
        float direct = lightOnFace * spread;
        if (direct > 0.0 && falloff > 0.0) {
            float bias = 0.0007 + 0.0015 * (1.0 - lightOnFace);
            vec3 receiver = worldPosition + normal * 0.026;
            if (i == 0) {
                direct *= visibility(floorLampShadow, floorLampViewProjection, receiver, lampShadowTexel, bias);
            } else if (i == 1) {
                direct *= visibility(deskLampShadow, deskLampViewProjection, receiver, lampShadowTexel, bias);
            } else if (i == 2) {
                direct *= visibility(bedsideLampShadow, bedsideLampViewProjection, receiver, lampShadowTexel, bias);
            } else if (i == 3) {
                direct *= visibility(kitchenLampShadow, kitchenLampViewProjection, receiver, lampShadowTexel, bias);
            }
        }
        // The bulbs and monitor housing stay luminous at the source.
        float sourceGlow = 1.0 - smoothstep(0.12, 0.50, length(toSource));
        electric += localEnergy[i] * max(direct, 0.57 * sourceGlow) *
                    falloff * falloff / (1.0 + 0.35 * distanceSquared);
    }

    OUTPUT = vec4(surfaceColor.rgb * (ambient + moonlight + electric), surfaceColor.a);
}
)";

constexpr auto beam_code = R"(
RECEIVE vec3 worldPosition;
RECEIVE vec4 surfaceColor;
RECEIVE vec2 apertureUv;
uniform mat4 lightViewProjection;
uniform sampler2D shadowMap;
uniform vec4 roomBounds;

void main() {
    if (worldPosition.y <= 0.0 || any(lessThan(worldPosition.xz, roomBounds.xy)) ||
        any(greaterThan(worldPosition.xz, roomBounds.zw))) {
        discard;
    }

    vec3 shadowCoord = (lightViewProjection * vec4(worldPosition, 1.0)).xyz * 0.5 + 0.5;
    vec2 encoded = SAMPLE(shadowMap, shadowCoord.xy).rg;
    float blocker = dot(encoded, vec2(1.0, 1.0 / 255.0));
    float unblocked = step(shadowCoord.z - 0.0007, blocker);
    vec2 edge = min(apertureUv, 1.0 - apertureUv);
    float feather = smoothstep(0.0, 0.085, min(edge.x, edge.y));
    float floorFade = smoothstep(0.0, 0.15, worldPosition.y);
    OUTPUT = vec4(surfaceColor.rgb, surfaceColor.a * feather * floorFade * unblocked);
}
)";

void draw_beam_slices() {
    constexpr int slices = 72;
    const auto vertex = [](Vector3 position, float u, float v) {
        rlTexCoord2f(u, v);
        rlVertex3f(position.x, position.y, position.z);
    };

    rlCheckRenderBatchLimit(slices * 4 * static_cast<int>(scene::windows.size()));
    rlBegin(RL_QUADS);
    for (const auto& window : scene::windows) {
        const float max_travel = (window.center.y + scene::window_half_size.y) /
                                 scene::moon_direction.y;
        const Vector3 glass_offset = scene::pane_ray_offset(window);
        for (int slice = 0; slice < slices; ++slice) {
            const float fraction = (slice + 0.5F) / slices;
            const float distance = fraction * max_travel;
            const Vector3 offset = Vector3Add(Vector3Scale(scene::moon_direction, -distance), glass_offset);
            const auto corner = [&](float x, float y) {
                return Vector3Add(scene::window_point(window, x * scene::window_half_size.x,
                                                      y * scene::window_half_size.y, 0), offset);
            };
            const auto opacity = static_cast<unsigned char>(10.0F * (1.0F - fraction));
            rlColor4ub(101, 168, 246, opacity);
            vertex(corner(-1, -1), 0, 0);
            vertex(corner(1, -1), 1, 0);
            vertex(corner(1, 1), 1, 1);
            vertex(corner(-1, 1), 0, 1);
        }
    }
    rlEnd();
}

Shader load_shader(const char* body) {
    const std::string vertex = std::string(vertex_preamble) + vertex_code;
    const std::string fragment = std::string(fragment_preamble) + body;
    return LoadShaderFromMemory(vertex.c_str(), fragment.c_str());
}

bool is_custom(Shader shader) {
    return shader.id != 0 && shader.id != rlGetShaderIdDefault();
}

RenderTexture2D load_shadow_map(int size) {
    const RenderTexture2D target = LoadRenderTexture(size, size);
    if (IsRenderTextureValid(target)) {
        SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
        SetTextureWrap(target.texture, TEXTURE_WRAP_CLAMP);
    }
    return target;
}

}  // namespace

Lighting::Lighting() {
#ifdef __EMSCRIPTEN__
    if (!emscripten_webgl_enable_extension(emscripten_webgl_get_current_context(),
                                          "OES_standard_derivatives")) {
        TraceLog(LOG_WARNING, "Lighting: WebGL derivatives are unavailable");
        return;
    }
#endif
    depth_ = load_shader(depth_code);
    lit_ = load_shader(lighting_code);
    beams_ = load_shader(beam_code);
    if (!is_custom(depth_) || !is_custom(lit_) || !is_custom(beams_)) {
        return;
    }

    shadow_map_ = load_shadow_map(shadow_size);
    for (auto& shadow : lamp_shadows_) {
        shadow.map = load_shadow_map(lamp_shadow_size);
    }
    if (!ready()) {
        return;
    }

    constexpr std::array lamp_samplers{"floorLampShadow", "deskLampShadow",
                                      "bedsideLampShadow", "kitchenLampShadow"};
    constexpr std::array lamp_matrices{"floorLampViewProjection", "deskLampViewProjection",
                                       "bedsideLampViewProjection", "kitchenLampViewProjection"};
    const float lamp_texel = 1.0F / lamp_shadow_size;
    for (std::size_t i = 0; i < lamp_shadows_.size(); ++i) {
        const int unit = first_lamp_unit + static_cast<int>(i);
        SetShaderValue(lit_, GetShaderLocation(lit_, lamp_samplers[i]), &unit, SHADER_UNIFORM_INT);
        lamp_shadows_[i].matrix_location = GetShaderLocation(lit_, lamp_matrices[i]);
    }
    SetShaderValue(lit_, GetShaderLocation(lit_, "lampShadowTexel"), &lamp_texel, SHADER_UNIFORM_FLOAT);

    const Vector3 direction = Vector3Normalize(scene::moon_direction);
    const float texel = 1.0F / shadow_size;
    const Vector4 room_bounds{-scene::half_width, -scene::half_depth, scene::half_width, scene::front_edge};
    std::array<Vector3, scene::windows.size()> window_origins{};
    std::array<Vector4, scene::windows.size()> window_axes{};
    std::array<Vector2, scene::windows.size()> pane_offsets{};
    for (std::size_t i = 0; i < scene::windows.size(); ++i) {
        const auto& window = scene::windows[i];
        window_origins[i] = window.center;
        window_axes[i] = {window.inward.x, window.inward.z, window.across.x, window.across.z};
        const Vector3 offset = scene::pane_ray_offset(window);
        pane_offsets[i] = {Vector3DotProduct(offset, window.across), offset.y};
    }
    std::array<Vector4, scene::local_lights.size()> positions{};
    std::array<Vector3, scene::local_lights.size()> energies{};
    std::array<Vector3, scene::local_lights.size()> directions{};
    for (std::size_t i = 0; i < scene::local_lights.size(); ++i) {
        const auto& light = scene::local_lights[i];
        positions[i] = {light.position.x, light.position.y, light.position.z, light.radius};
        energies[i] = Vector3Scale(light.color, light.power);
        directions[i] = light.facing;
    }
    light_vp_location_ = GetShaderLocation(lit_, "lightViewProjection");
    beam_vp_location_ = GetShaderLocation(beams_, "lightViewProjection");
    SetShaderValue(beams_, GetShaderLocation(beams_, "shadowMap"), &shadow_unit, SHADER_UNIFORM_INT);
    SetShaderValue(beams_, GetShaderLocation(beams_, "roomBounds"), &room_bounds, SHADER_UNIFORM_VEC4);
    SetShaderValue(lit_, GetShaderLocation(lit_, "lightDirection"), &direction, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit_, GetShaderLocation(lit_, "shadowTexel"), &texel, SHADER_UNIFORM_FLOAT);
    SetShaderValue(lit_, GetShaderLocation(lit_, "shadowMap"), &shadow_unit, SHADER_UNIFORM_INT);
    SetShaderValue(lit_, GetShaderLocation(lit_, "windowHalfSize"), &scene::window_half_size, SHADER_UNIFORM_VEC2);
    SetShaderValue(lit_, GetShaderLocation(lit_, "windowDepth"), &scene::window_depth, SHADER_UNIFORM_FLOAT);
    constexpr auto house = scene::house_footprint;
    constexpr Vector4 house_bounds{house.x, house.y, house.x + house.width, house.y + house.height};
    SetShaderValue(lit_, GetShaderLocation(lit_, "houseBounds"), &house_bounds, SHADER_UNIFORM_VEC4);
    SetShaderValueV(lit_, GetShaderLocation(lit_, "paneOffset[0]"), pane_offsets.data(),
                    SHADER_UNIFORM_VEC2, static_cast<int>(pane_offsets.size()));
    SetShaderValueV(lit_, GetShaderLocation(lit_, "windowOrigin[0]"), window_origins.data(),
                    SHADER_UNIFORM_VEC3, static_cast<int>(window_origins.size()));
    SetShaderValueV(lit_, GetShaderLocation(lit_, "windowAxes[0]"), window_axes.data(),
                    SHADER_UNIFORM_VEC4, static_cast<int>(window_axes.size()));
    SetShaderValueV(lit_, GetShaderLocation(lit_, "localPositionRadius[0]"), positions.data(),
                    SHADER_UNIFORM_VEC4, static_cast<int>(positions.size()));
    SetShaderValueV(lit_, GetShaderLocation(lit_, "localEnergy[0]"), energies.data(),
                    SHADER_UNIFORM_VEC3, static_cast<int>(energies.size()));
    SetShaderValueV(lit_, GetShaderLocation(lit_, "localFacing[0]"), directions.data(),
                    SHADER_UNIFORM_VEC3, static_cast<int>(directions.size()));
}

Lighting::~Lighting() {
    for (const auto& shadow : lamp_shadows_) {
        if (shadow.map.id != 0) {
            UnloadRenderTexture(shadow.map);
        }
    }
    if (shadow_map_.id != 0) {
        UnloadRenderTexture(shadow_map_);
    }
    if (is_custom(lit_)) {
        UnloadShader(lit_);
    }
    if (is_custom(depth_)) {
        UnloadShader(depth_);
    }
    if (is_custom(beams_)) {
        UnloadShader(beams_);
    }
}

bool Lighting::ready() const {
    return IsRenderTextureValid(shadow_map_) &&
           std::ranges::all_of(lamp_shadows_, [](const LampShadow& shadow) {
               return IsRenderTextureValid(shadow.map);
           });
}

Matrix Lighting::draw_shadow_map(RenderTexture2D target, Camera3D camera, Matrix projection,
                                 const PlayerPose& player, const scene::Doors& doors) const {
    BeginTextureMode(target);
    ClearBackground(WHITE);
    BeginMode3D(camera);
    rlSetMatrixProjection(projection);
    const Matrix view_projection = MatrixMultiply(rlGetMatrixModelview(), projection);
    BeginShaderMode(depth_);
    scene::draw(camera, player, doors, scene::DrawPass::shadows);
    EndShaderMode();
    EndMode3D();
    EndTextureMode();
    return view_projection;
}

void Lighting::draw(Camera3D camera, const PlayerPose& player, const scene::Doors& doors) const {
    constexpr Vector3 moon_focus{0, 0, (scene::yard_front + scene::yard_back) / 2};
    const Camera3D light_camera{
        .position = Vector3Add(moon_focus, Vector3Scale(Vector3Normalize(scene::moon_direction), 27.0F)),
        .target = moon_focus,
        .up = {0, 1, 0},
        .fovy = 30.0F,
        .projection = CAMERA_ORTHOGRAPHIC,
    };
    constexpr double extent = 22.5;
    const Matrix light_projection = MatrixOrtho(-extent, extent, -extent, extent, 0.1, 50.0);
    const Matrix light_vp = draw_shadow_map(shadow_map_, light_camera, light_projection, player, doors);

    for (std::size_t i = 0; i < lamp_shadows_.size(); ++i) {
        const auto& lamp = scene::shadow_lamps[i];
        auto& shadow = lamp_shadows_[i];
        // A player outside the lamp radius cannot cast into its lit area. Allow for the model height.
        const float reach = lamp.radius + 2.0F;
        const bool in_range = Vector3DistanceSqr(player.feet, lamp.position) <= reach * reach;
        const bool changed = Vector3DistanceSqr(player.feet, shadow.last_pose.feet) > 0.0F ||
                             player.heading != shadow.last_pose.heading ||
                             player.roll_progress != shadow.last_pose.roll_progress;
        if (shadow.rendered && shadow.door_revision == doors.revision() &&
            in_range == shadow.player_in_range && (!in_range || !changed)) {
            continue;
        }
        const Camera3D lamp_camera{
            .position = lamp.position,
            .target = {lamp.position.x, 0, lamp.position.z},
            .up = {0, 0, -1},
            .fovy = 142.0F,
            .projection = CAMERA_PERSPECTIVE,
        };
        const Matrix lamp_projection = MatrixPerspective(lamp_camera.fovy * DEG2RAD, 1.0, 0.12, lamp.radius);
        const Matrix lamp_vp = draw_shadow_map(shadow.map, lamp_camera, lamp_projection, player, doors);
        SetShaderValueMatrix(lit_, shadow.matrix_location, lamp_vp);
        shadow.last_pose = player;
        shadow.door_revision = doors.revision();
        shadow.rendered = true;
        shadow.player_in_range = in_range;
    }

    SetShaderValueMatrix(lit_, light_vp_location_, light_vp);
    SetShaderValueMatrix(beams_, beam_vp_location_, light_vp);
    rlActiveTextureSlot(shadow_unit);
    rlEnableTexture(shadow_map_.texture.id);
    for (std::size_t i = 0; i < lamp_shadows_.size(); ++i) {
        rlActiveTextureSlot(first_lamp_unit + static_cast<int>(i));
        rlEnableTexture(lamp_shadows_[i].map.texture.id);
    }
    rlActiveTextureSlot(0);

    BeginMode3D(camera);
    BeginShaderMode(lit_);
    scene::draw(camera, player, doors);
    EndShaderMode();

    BeginBlendMode(BLEND_ADDITIVE);
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    BeginShaderMode(beams_);
    draw_beam_slices();
    EndShaderMode();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
    EndBlendMode();
    EndMode3D();

    for (int unit = shadow_unit; unit < first_lamp_unit + static_cast<int>(lamp_shadows_.size()); ++unit) {
        rlActiveTextureSlot(unit);
        rlDisableTexture();
    }
    rlActiveTextureSlot(0);
}

}  // namespace thiefs_road::render
