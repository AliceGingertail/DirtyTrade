#include "player.hpp"
#include "../draw_primitives.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace thiefs_road {
namespace {

using render::box;

constexpr Color coat{49, 68, 87, 255};
constexpr Color hood{81, 104, 124, 255};
constexpr Color leather{27, 38, 50, 255};
constexpr Color mask{33, 45, 59, 255};

struct BodyPose {
    // Each joint is measured forward and up from the player's origin.
    Vector2 hip;
    Vector2 shoulder;
    Vector2 head;
    Vector2 knee;
    Vector2 ankle;
    Vector2 elbow;
    Vector2 hand;
    float head_pitch;
    float boot_pitch;
};

constexpr BodyPose crouch{
    {-0.16F, 0.57F}, {0.10F, 1.00F}, {0.24F, 1.21F},
    {0.16F, 0.34F}, {-0.04F, 0.10F}, {0.02F, 0.70F}, {0.24F, 0.59F},
    8.0F, 0.0F,
};
constexpr BodyPose reach{
    {-0.22F, 0.42F}, {0.18F, 0.67F}, {0.40F, 0.79F},
    {0.19F, 0.28F}, {-0.04F, 0.10F}, {0.34F, 0.36F}, {0.47F, 0.09F},
    28.0F, 0.0F,
};
constexpr BodyPose tuck{
    {-0.22F, 0.42F}, {0.20F, 0.77F}, {0.06F, 0.64F},
    {0.19F, 0.49F}, {-0.02F, 0.25F}, {0.34F, 0.62F}, {0.17F, 0.45F},
    86.0F, -22.0F,
};
constexpr BodyPose land{
    {-0.22F, 0.39F}, {0.10F, 0.72F}, {0.32F, 0.85F},
    {0.17F, 0.32F}, {0.01F, 0.10F}, {0.26F, 0.54F}, {0.50F, 0.44F},
    20.0F, 0.0F,
};

struct RollFrame {
    float time;
    const BodyPose& body;
    float pitch;
};

constexpr std::array roll_frames{
    RollFrame{0.0F, crouch, 0.0F},
    RollFrame{0.16F, reach, 0.0F},
    RollFrame{0.34F, tuck, 100.0F},
    RollFrame{0.63F, tuck, 260.0F},
    RollFrame{0.84F, land, 360.0F},
    RollFrame{1.0F, crouch, 360.0F},
};

constexpr Vector2 roll_center{0.05F, 0.44F};
constexpr Vector3 boot_size{0.21F, 0.14F, 0.34F};
constexpr float boot_forward = 0.08F;
constexpr float boot_drop = 0.03F;
constexpr float head_radius = 0.26F;

BodyPose interpolate(const BodyPose& from, const BodyPose& to, float t) {
    return {
        Vector2Lerp(from.hip, to.hip, t),
        Vector2Lerp(from.shoulder, to.shoulder, t),
        Vector2Lerp(from.head, to.head, t),
        Vector2Lerp(from.knee, to.knee, t),
        Vector2Lerp(from.ankle, to.ankle, t),
        Vector2Lerp(from.elbow, to.elbow, t),
        Vector2Lerp(from.hand, to.hand, t),
        Lerp(from.head_pitch, to.head_pitch, t),
        Lerp(from.boot_pitch, to.boot_pitch, t),
    };
}

void ellipsoid(Vector3 center, Vector3 radius, Color color) {
    rlPushMatrix();
    rlTranslatef(center.x, center.y, center.z);
    rlScalef(radius.x, radius.y, radius.z);
    DrawSphereEx({}, 1.0F, 12, 16, color);
    rlPopMatrix();
}

float pitch_between(Vector2 from, Vector2 to) {
    return std::atan2(to.x - from.x, to.y - from.y) * RAD2DEG;
}

void limb(float x, Vector2 from, Vector2 to, Vector2 radius, Color color) {
    const Vector2 center = Vector2Lerp(from, to, 0.5F);
    rlPushMatrix();
    rlTranslatef(x, center.y, center.x);
    rlRotatef(pitch_between(from, to), 1, 0, 0);
    ellipsoid({}, {radius.x, Vector2Distance(from, to) * 0.5F + 0.05F, radius.y}, color);
    rlPopMatrix();
}

void draw_body(const BodyPose& pose) {
    for (float x : {-0.14F, 0.14F}) {
        limb(x, pose.hip, pose.knee, {0.12F, 0.125F}, leather);
        limb(x, pose.knee, pose.ankle, {0.10F, 0.105F}, leather);
        rlPushMatrix();
        rlTranslatef(x, pose.ankle.y, pose.ankle.x);
        rlRotatef(pose.boot_pitch, 1, 0, 0);
        box({0, -boot_drop, boot_forward}, boot_size, mask);
        rlPopMatrix();
    }

    rlPushMatrix();
    rlTranslatef(0, pose.hip.y, pose.hip.x);
    rlRotatef(pitch_between(pose.hip, pose.shoulder), 1, 0, 0);
    const float torso_length = Vector2Distance(pose.hip, pose.shoulder);
    ellipsoid({0, torso_length * 0.50F, 0}, {0.29F, torso_length * 0.61F, 0.195F}, coat);
    box({0, 0.08F, 0.15F}, {0.44F, 0.075F, 0.12F}, leather);
    box({0.06F, 0.08F, 0.22F}, {0.09F, 0.075F, 0.035F}, {224, 172, 100, 255});
    box({-0.13F, torso_length * 0.57F, -0.18F}, {0.27F, 0.25F, 0.17F}, {119, 88, 66, 255});
    rlPopMatrix();

    for (float x : {-0.28F, 0.28F}) {
        limb(x, pose.shoulder, pose.elbow, {0.09F, 0.095F}, coat);
        limb(x, pose.elbow, pose.hand, {0.085F, 0.08F}, coat);
        ellipsoid({x, pose.hand.y, pose.hand.x}, {0.075F, 0.08F, 0.08F}, leather);
    }
    limb(0, pose.shoulder, pose.head, {0.20F, 0.16F}, coat);

    rlPushMatrix();
    rlTranslatef(0, pose.head.y, pose.head.x);
    rlRotatef(pose.head_pitch, 1, 0, 0);
    ellipsoid({}, {0.26F, head_radius, 0.25F}, hood);
    ellipsoid({0, 0.02F, 0.17F}, {0.18F, 0.17F, 0.085F}, leather);
    ellipsoid({0, -0.06F, 0.205F}, {0.17F, 0.09F, 0.065F}, mask);
    for (float x : {-0.075F, 0.075F}) {
        box({x, 0.04F, 0.247F}, {0.045F, 0.020F, 0.020F}, {227, 205, 171, 255});
    }
    rlPopMatrix();
}

float roll_center_height(const BodyPose& pose, float pitch) {
    const auto rotated_y = [](Vector2 point, float angle) {
        return point.y * std::cos(angle) - point.x * std::sin(angle);
    };
    const float angle = pitch * DEG2RAD;
    const auto height = [&](Vector2 point) {
        return rotated_y(Vector2Subtract(point, roll_center), angle);
    };
    const float boot_angle = angle + pose.boot_pitch * DEG2RAD;
    const float sole = height(pose.ankle) + rotated_y({boot_forward, -boot_drop}, boot_angle) -
                       (boot_size.y * std::abs(std::cos(boot_angle)) +
                        boot_size.z * std::abs(std::sin(boot_angle))) * 0.5F;
    // Keep the planted feet or the curled silhouette in contact with the floor.
    const float lowest = std::min({sole, height(pose.head) - head_radius,
                                   height(pose.shoulder) - 0.22F, height(pose.hip) - 0.16F,
                                   height(pose.knee) - 0.125F, height(pose.elbow) - 0.095F,
                                   height(pose.hand) - 0.08F});
    return -lowest;
}

void draw_roll(float progress) {
    const float time = std::clamp(progress, 0.0F, 1.0F);
    const auto next = std::max(roll_frames.begin() + 1,
                               std::ranges::lower_bound(roll_frames, time, {}, &RollFrame::time));
    const auto& to = *next;
    const auto& from = *(next - 1);
    const float t = (time - from.time) / (to.time - from.time);
    const BodyPose body = interpolate(from.body, to.body, t * t * (3.0F - 2.0F * t));
    const float pitch = Lerp(from.pitch, to.pitch, t);
    rlTranslatef(0, roll_center_height(body, pitch), roll_center.x);
    rlRotatef(pitch, 1, 0, 0);
    rlTranslatef(0, -roll_center.y, -roll_center.x);
    draw_body(body);
}

}  // namespace

void Player::draw(const PlayerPose& pose) {
    rlPushMatrix();
    rlTranslatef(pose.feet.x, pose.feet.y, pose.feet.z);
    rlRotatef(pose.heading, 0, 1, 0);
    if (pose.roll_progress) {
        draw_roll(*pose.roll_progress);
    } else {
        draw_body(crouch);
    }
    rlPopMatrix();
}

}  // namespace thiefs_road
