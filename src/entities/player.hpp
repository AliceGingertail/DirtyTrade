#pragma once

#include <raylib.h>

#include <optional>

namespace thiefs_road {

struct PlayerPose {
    Vector3 feet{};
    float heading{};
    std::optional<float> roll_progress{};
};

class Player final {
public:
    static void draw(const PlayerPose& pose);
};

}  // namespace thiefs_road
