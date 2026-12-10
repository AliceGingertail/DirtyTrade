#include "player.hpp"
#include "../draw_primitives.hpp"

#include <rlgl.h>

#include <initializer_list>

namespace thiefs_road {
namespace {

using render::box;

constexpr Color shadow{34, 30, 37, 255};

void ellipsoid(Vector3 center, Vector3 radius, Color color) {
    rlPushMatrix();
    rlTranslatef(center.x, center.y, center.z);
    rlScalef(radius.x, radius.y, radius.z);
    DrawSphereEx({}, 1.0F, 12, 16, color);
    rlPopMatrix();
}

}  // namespace

void Player::draw(Vector3 feet, float heading) {
    constexpr Color coat{49, 68, 87, 255};
    constexpr Color hood{81, 104, 124, 255};
    constexpr Color leather{27, 38, 50, 255};
    constexpr Color mask{33, 45, 59, 255};
    constexpr Color buckle{224, 172, 100, 255};

    DrawCylinder({feet.x, 0.031F, feet.z}, 0.46F, 0.46F, 0.008F, 20, shadow);
    rlPushMatrix();
    rlTranslatef(feet.x, feet.y, feet.z);
    rlRotatef(heading, 0, 1, 0);

    for (float x : {-0.14F, 0.14F}) {
        box({x, 0.28F, 0}, {0.20F, 0.44F, 0.24F}, leather);
        box({x, 0.08F, 0.07F}, {0.22F, 0.15F, 0.36F}, mask);
    }
    ellipsoid({0, 0.81F, 0}, {0.32F, 0.39F, 0.24F}, coat);
    for (float x : {-0.31F, 0.31F}) {
        ellipsoid({x, 0.79F, 0.04F}, {0.11F, 0.30F, 0.13F}, coat);
        ellipsoid({x, 0.58F, 0.09F}, {0.10F, 0.11F, 0.10F}, leather);
    }
    box({0, 0.64F, 0.17F}, {0.50F, 0.085F, 0.13F}, leather);
    box({0.06F, 0.64F, 0.25F}, {0.11F, 0.09F, 0.05F}, buckle);
    box({-0.18F, 0.77F, -0.21F}, {0.32F, 0.34F, 0.21F}, {119, 88, 66, 255});

    ellipsoid({0, 1.17F, 0}, {0.30F, 0.15F, 0.27F}, coat);
    ellipsoid({0, 1.44F, -0.035F}, {0.29F, 0.33F, 0.30F}, hood);
    ellipsoid({0, 1.47F, 0.18F}, {0.208F, 0.219F, 0.106F}, leather);
    ellipsoid({0, 1.38F, 0.235F}, {0.197F, 0.115F, 0.08F}, mask);
    for (float x : {-0.085F, 0.085F}) {
        box({x, 1.51F, 0.273F}, {0.055F, 0.023F, 0.023F}, {227, 205, 171, 255});
    }
    rlPopMatrix();
}

}  // namespace thiefs_road
