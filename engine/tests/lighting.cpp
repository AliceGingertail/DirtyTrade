#include "engine/lighting.h"

#include <array>
#include <cstdlib>
#include <iostream>

using namespace thiefs_road::engine;

namespace {

void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

}  // namespace

int main() {
    constexpr std::array lamp{PointLight{{0, 0}, WHITE, 120, 1}};
    constexpr std::array furniture{Block{{-8, -8, 16, 16}}, Block{{25, -8, 8, 16}}};
    check(Lighting::lit({-30, 0}, furniture, lamp, {}), "A lamp must light the space beside its own furniture.");
    check(!Lighting::lit({45, 0}, furniture, lamp, {}), "Other furniture must still cast a shadow across the lamp's light.");

    constexpr std::array openings{
        Aperture{{0, -18}, {0, -9}, {-1, 0}},
        Aperture{{0, 9}, {0, 18}, {-1, 0}},
        Aperture{{0, 36}, {0, 50}, {1, 0}},
    };
    const std::array projected{ApertureLight{{1, 0}, WHITE, 180, 1, openings}};
    constexpr std::array blocks{
        Block{{-4, -9, 4, 18}},
        Block{{-4, 9, 4, 9}, sight | interaction},
    };
    check(Lighting::lit({60, -13}, blocks, {}, projected), "The upper beam must remain parallel to the incoming light.");
    check(Lighting::lit({60, 13}, blocks, {}, projected), "The lower beam must pass through the glass.");
    check(!Lighting::lit({60, 26}, blocks, {}, projected), "A distant source must keep the beam from widening.");
    check(!Lighting::lit({60, 0}, blocks, {}, projected), "The wall between the windows must stay in shade.");
    check(!Lighting::lit({60, 43}, blocks, {}, projected), "A window facing away from the source must stay dark.");
    check(!Lighting::lit({125, 13}, blocks, {}, projected), "The beam's visibility must fade with distance from the window.");
    check(move({-8, 13}, {5, 0}, 2, blocks).x == -8, "Glass must keep its movement collider.");

    constexpr std::array shaded{
        blocks[0], blocks[1], Block{{25, 10, 9, 8}},
    };
    check(!Lighting::lit({60, 13}, shaded, {}, projected), "An obstacle after the opening must cast a shadow.");
    check(Lighting::lit({60, -13}, shaded, {}, projected), "An occluder must leave the other beam lit.");

    constexpr std::array outside_blocker{
        blocks[0], blocks[1], Block{{-240, 8, 8, 8}},
    };
    check(!Lighting::lit({60, 13}, outside_blocker, {}, projected), "An obstacle far before the opening must block the source.");

    constexpr std::array corner_openings{
        Aperture{{100, 60}, {100, 80}, {1, 0}},
        Aperture{{20, 110}, {40, 110}, {0, 1}},
    };
    const std::array diagonal{ApertureLight{{-4, -3}, WHITE, 180, 1, corner_openings}};
    check(Lighting::lit({76, 52}, {}, {}, diagonal), "Light entering the east wall must use the shared direction.");
    check(Lighting::lit({6, 92}, {}, {}, diagonal), "Light entering the south wall must use the same direction.");
    check(!Lighting::lit({6, 82}, {}, {}, diagonal), "The south beam must keep the projected width of its opening.");
}
