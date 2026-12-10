#pragma once

#include "entities/player.hpp"
#include "room_layout.hpp"

namespace thiefs_road::scene {

class Doors;

bool can_stand(Vector3 feet);
bool walls_block_light(Vector3 point, Vector3 source);
enum class DrawPass { color, shadows };

void draw(Camera3D camera, const PlayerPose& player, const Doors& doors, DrawPass pass = DrawPass::color);

}  // namespace thiefs_road::scene
