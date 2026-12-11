#include "entities/residents.h"
#include "engine/lighting.h"

#include <raymath.h>

#include <array>
#include <cstdlib>
#include <iostream>

using thiefs_road::engine::Block;
using thiefs_road::engine::Lighting;
using thiefs_road::engine::PointLight;
using thiefs_road::scene::WalkingResident;

namespace {

using Attention = WalkingResident::Attention;
constexpr float tick = 1.F / 60;

void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

Vector2 target(const WalkingResident& resident, float degrees, float distance = 70) {
    return Vector2Add(resident.position(), Vector2Rotate({distance, 0}, 2.25F + degrees * DEG2RAD));
}

}  // namespace

int main() {
    WalkingResident resident({});
    for (float side : {-1.F, 1.F}) {
        resident.reset();
        const Vector2 position = resident.position();
        const Vector2 peripheral = target(resident, side * 65);
        check(!resident.update(tick, {}, peripheral) && resident.attention() == Attention::scanning &&
                  Vector2DistanceSqr(position, resident.position()) == 0,
              "A peripheral sighting should stop the resident to look around.");
        for (int frame = 0; frame < 30 && resident.attention() == Attention::scanning; ++frame) {
            check(!resident.update(tick, {}, peripheral), "The resident must close the distance before capturing the player.");
        }
        check(resident.attention() == Attention::chasing, "The sight sector must turn with the resident during a scan.");

        resident.reset();
        (void)resident.update(tick, {}, target(resident, side * 46));
        check(resident.attention() == Attention::scanning, "The central sector must stop at 45 degrees on either side.");

        resident.reset();
        check(!resident.update(tick, {}, target(resident, side * 44)) && resident.attention() == Attention::chasing,
              "Entering the central sector should start the chase.");

        resident.reset();
        (void)resident.update(tick, {}, target(resident, side * 74));
        check(resident.attention() == Attention::scanning, "The side sector must extend 30 degrees beyond the central one.");

        resident.reset();
        (void)resident.update(tick, {}, target(resident, side * 76));
        check(resident.attention() == Attention::routine, "The resident must ignore a target outside both sectors.");
    }

    resident.reset();
    const Vector2 player = target(resident, 0, 320);
    const Vector2 beyond = target(resident, 0, 350);
    const std::array far_wall{Block{{beyond.x - 6, beyond.y - 6, 12, 12}}};
    (void)resident.update(tick, far_wall, player);
    check(resident.attention() == Attention::chasing, "A distant target in front of the wall must be visible.");

    resident.reset();
    const Vector2 between = Vector2Lerp(resident.position(), player, .5F);
    const std::array wall{Block{{between.x - 6, between.y - 6, 12, 12}}};
    (void)resident.update(tick, wall, player);
    check(resident.attention() == Attention::routine, "A wall in front of the target must block the resident's view.");

    resident.reset();
    check(!resident.update(tick, {}) && resident.attention() == Attention::routine,
          "A hidden player should not trigger detection.");

    const Vector2 first_position = resident.position();
    const Vector2 visible = target(resident, 0);
    bool caught = false;
    for (int frame = 0; frame < 45 && !caught; ++frame) {
        caught = resident.update(tick, {}, visible);
    }
    check(caught && Vector2Distance(first_position, resident.position()) > 45,
          "The resident must run toward a visible target and capture it at close range.");
    check(!resident.update(tick, {}), "A player hidden by a roll must not be captured at close range.");

    for (int frame = 0; frame < 250; ++frame) (void)resident.update(tick, {});
    check(resident.attention() == Attention::routine, "The resident must return to the routine after losing the target.");

    resident.reset();
    const Vector2 last_seen = target(resident, 0, 70);
    const Vector2 in_shade = target(resident, 0, 120);
    const std::array lamp{PointLight{last_seen, WHITE, 70, 1}};
    const auto observe = [&](Vector2 position) {
        const auto exposed = Lighting::lit(position, {}, lamp, {}) ? std::optional{position} : std::nullopt;
        return resident.update(tick, {}, exposed);
    };
    check(!observe(last_seen) && resident.attention() == Attention::chasing, "Light must expose the player to the resident.");
    for (int frame = 0; frame < 60 && resident.attention() == Attention::chasing; ++frame) {
        check(!observe(in_shade), "The resident must lose a player who enters the shade.");
    }
    check(resident.attention() == Attention::scanning && Vector2Distance(resident.position(), last_seen) < 5,
          "The resident must stop and look around at the last seen position.");
}
