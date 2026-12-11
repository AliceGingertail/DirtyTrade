#include "residents.h"

#include "../scene.h"
#include <raymath.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace thiefs_road::scene {
namespace {

struct Stop {
    Vector2 _position;
    float _pause;
    float _heading;
};

constexpr std::array stops{
    Stop{{498, 684}, 1.8F, 2.25F},   // Bedroom, beside the bed.
    Stop{{802, 716}, 2.1F, -.80F},   // Kitchen, facing the counter.
    Stop{{866, 468}, 3.2F, -1.30F},  // Computer, next to the chair.
};
constexpr float sleep_period = 2.6F;
constexpr float walking_speed = 107.F;
constexpr float running_speed = 205.F;
constexpr float resident_radius = 9.F;
constexpr float central_half_angle = 45 * DEG2RAD;
constexpr float peripheral_angle = 30 * DEG2RAD;
constexpr float scan_duration = 1.15F;
constexpr float capture_radius = 19.F;

bool clear_run(Vector2 from, Vector2 to, std::span<const engine::Block> blocks) {
    const Vector2 direction = Vector2Normalize(Vector2Subtract(to, from));
    const Vector2 side{-direction.y * resident_radius, direction.x * resident_radius};
    return engine::clear(from, to, blocks) &&
        engine::clear(Vector2Add(from, side), Vector2Add(to, side), blocks) &&
        engine::clear(Vector2Subtract(from, side), Vector2Subtract(to, side), blocks);
}

}  // namespace

SleepingResident::SleepingResident()
    : Entity({bedroom_bed.x + 34, bedroom_bed.y + 25}) {}

void SleepingResident::reset() { _sleep_clock = 0; }

void SleepingResident::update(float seconds) {
    _sleep_clock = std::fmod(_sleep_clock + seconds, sleep_period);
}

void SleepingResident::draw() const {
    const float x = _position.x;
    const float y = _position.y;
    const float breath = .6F * std::sin(_sleep_clock / sleep_period * 2 * PI);
    constexpr Color hair{73, 43, 42, 255};
    constexpr Color skin{227, 170, 140, 255};
    constexpr Color blanket{129, 83, 113, 255};

    DrawRectangleRounded({x - 22, y + 11, 48, 71}, .38F, 9, {77, 52, 77, 255});
    DrawRectangleRounded({x - 20, y + 9 - breath, 43, 69 + breath}, .40F, 9, blanket);
    DrawLineEx({x - 15, y + 28}, {x + 19, y + 27}, 2, {157, 105, 133, 255});
    DrawLineEx({x - 9, y + 66}, {x + 12, y + 68}, 1, {102, 69, 97, 255});

    DrawLineEx({x - 9, y + 2}, {x - 12, y + 23}, 11, hair);
    DrawCircleV({x - 3, y - 1}, 13, hair);
    DrawCircleV({x + 1, y + 2}, 9.5F, skin);
    DrawLineEx({x - 8, y - 3}, {x + 4, y - 7}, 4, hair);
    DrawLineEx({x + 1, y + 1}, {x + 6, y + 2}, 1.1F, {94, 58, 59, 255});
    DrawLineEx({x + 12, y + 12}, {x + 8, y + 23 - breath}, 5, skin);
    DrawCircleV({x + 6, y + 24 - breath}, 3, skin);
}

void SleepingResident::draw_sleep_hint(Camera2D camera) const {
    const float progress = _sleep_clock / sleep_period;
    const float opacity = std::min({1.F, progress * 5, (1 - progress) * 4});
    const Vector2 anchor = GetWorldToScreen2D({_position.x + 17, _position.y - 7}, camera);
    const int x = static_cast<int>(anchor.x + progress * 17);
    const int y = static_cast<int>(anchor.y - progress * 23);
    DrawText("Zzz...", x + 1, y + 1, 16, Fade({17, 26, 42, 255}, opacity));
    DrawText("Zzz...", x, y, 16, Fade({183, 212, 233, 255}, opacity));
}

WalkingResident::WalkingResident(std::span<const engine::Block> navigation_obstacles)
    : Entity(stops.front()._position), _navigation({14, 72, 1272, 896}, 8, 13, navigation_obstacles) {
    reset();
}

void WalkingResident::reset() {
    _position = stops.front()._position;
    _path.clear();
    _waypoint = 0;
    _destination = 1;
    _attention = Attention::routine;
    _wait = stops.front()._pause;
    _heading = stops.front()._heading;
    _stride = 0;
    _scan_cooldown = 0;
}

bool WalkingResident::update(float seconds, std::span<const engine::Block> blocks, std::optional<Vector2> player) {
    _scan_cooldown = std::max(0.F, _scan_cooldown - seconds);
    if (_attention == Attention::scanning) scan(seconds);

    const Vector2 offset = player ? Vector2Subtract(*player, _position) : Vector2{};
    const float distance = Vector2LengthSqr(offset);
    const float angle = distance > .001F ? std::remainder(std::atan2(offset.y, offset.x) - _heading, 2 * PI) : 0.F;
    const float offset_angle = std::abs(angle);
    const bool inside_sector = offset_angle <= central_half_angle + peripheral_angle;
    const bool in_reach = distance <= capture_radius * capture_radius;
    const bool clear_view = player && (inside_sector || (_attention == Attention::chasing && in_reach)) &&
        engine::clear(_position, *player, blocks);
    const bool central = clear_view && offset_angle <= central_half_angle;
    const bool peripheral = clear_view && inside_sector;

    if (central && _attention != Attention::chasing) {
        _attention = Attention::chasing;
        _path.clear();
        _replan = 0;
        _wait = 0;
    }
    if (_attention == Attention::chasing) {
        if (clear_view && in_reach) return true;
        if (peripheral) {
            _last_seen = *player;
            _memory = 2.4F;
        } else {
            _memory -= seconds;
            if (_memory <= 0 || Vector2DistanceSqr(_last_seen, _position) < 16) {
                start_scan(1);
                return false;
            }
        }
        pursue(seconds, blocks);
        return false;
    }

    if (_attention == Attention::routine && peripheral && _scan_cooldown <= 0) {
        start_scan(angle > 0 ? 1.F : -1.F);
    }
    if (_attention == Attention::routine) update_routine(seconds, blocks);
    return false;
}

void WalkingResident::start_scan(float side) {
    if (_attention == Attention::chasing) _path.clear();
    _attention = Attention::scanning;
    _scan_heading = _heading;
    _scan_side = side;
    _scan_remaining = scan_duration;
    _stride = 0;
}

void WalkingResident::scan(float seconds) {
    _scan_remaining = std::max(0.F, _scan_remaining - seconds);
    const float sweep = 1 - _scan_remaining / scan_duration;
    _heading = _scan_heading + _scan_side * peripheral_angle * std::sin(sweep * 2 * PI);
    if (_scan_remaining == 0) {
        _heading = _scan_heading;
        _attention = Attention::routine;
        _scan_cooldown = .9F;
    }
}

void WalkingResident::pursue(float seconds, std::span<const engine::Block> blocks) {
    if (clear_run(_position, _last_seen, blocks)) {
        _path.clear();
        _replan = 0;
        move_toward(_last_seen, running_speed, seconds, blocks);
        return;
    }

    _replan -= seconds;
    if (_replan <= 0 && (_waypoint >= _path.size() || Vector2DistanceSqr(_path_goal, _last_seen) > 144)) {
        set_path(_last_seen);
        _replan = .22F;
    }
    follow_path(running_speed, seconds, blocks);
}

void WalkingResident::update_routine(float seconds, std::span<const engine::Block> blocks) {
    if (_wait > 0) {
        _wait = std::max(0.F, _wait - seconds);
        return;
    }
    const Stop& stop = stops[_destination];
    if (_path.empty()) {
        set_path(stop._position);
        if (_path.empty()) {
            _wait = .5F;
            return;
        }
    }

    if (follow_path(walking_speed, seconds, blocks)) {
        _path.clear();
        _destination = (_destination + 1) % stops.size();
        _wait = stop._pause;
        _heading = stop._heading;
        _stride = 0;
    }
}

void WalkingResident::set_path(Vector2 goal) {
    _path = _navigation.path(_position, goal, 18);
    _path_goal = goal;
    _waypoint = 0;
}

bool WalkingResident::follow_path(float speed, float seconds, std::span<const engine::Block> blocks) {
    while (_waypoint < _path.size() && Vector2DistanceSqr(_position, _path[_waypoint]) < .04F) ++_waypoint;
    if (_waypoint == _path.size()) return true;
    move_toward(_path[_waypoint], speed, seconds, blocks);
    return false;
}

void WalkingResident::move_toward(Vector2 goal, float speed, float seconds, std::span<const engine::Block> blocks) {
    const Vector2 offset = Vector2Subtract(goal, _position);
    const float distance = Vector2Length(offset);
    if (distance < .01F) return;
    const Vector2 step = Vector2Scale(offset, std::min(1.F, speed * seconds / distance));
    const Vector2 previous = _position;
    _position = engine::move(_position, step, resident_radius, blocks);
    const float moved = Vector2Distance(previous, _position);
    const float turn = std::remainder(std::atan2(offset.y, offset.x) - _heading, 2 * PI);
    _heading += turn * std::min(1.F, seconds * 12);
    _stride = moved > .01F ? _stride + moved * .18F : 0;
}

void WalkingResident::draw_alert(Camera2D camera) const {
    if (_attention == Attention::routine) return;
    const bool chasing = _attention == Attention::chasing;
    const Vector2 anchor = GetWorldToScreen2D({_position.x, _position.y - 23}, camera);
    const char* text = chasing ? "!" : "?";
    const int x = static_cast<int>(anchor.x) - MeasureText(text, 20) / 2;
    const int y = static_cast<int>(anchor.y) - 17;
    DrawText(text, x + 1, y + 1, 20, {18, 19, 30, 255});
    DrawText(text, x, y, 20, chasing ? Color{255, 112, 103, 255} : Color{245, 204, 124, 255});
}

void WalkingResident::draw() const {
    constexpr Color outline{38, 38, 47, 255};
    constexpr Color skin{203, 147, 112, 255};
    constexpr Color undershirt{221, 214, 194, 255};
    constexpr Color trousers{65, 75, 93, 255};

    DrawEllipse(int(_position.x + 2), int(_position.y + 3), 15, 11, {26, 28, 42, 150});
    const auto at = [&](Vector2 offset) { return Vector2Add(_position, Vector2Rotate(offset, _heading)); };
    const float step = std::sin(_stride) * 5;
    for (int side : {-1, 1}) {
        const Vector2 heel = at({-10 + step * side, side * 5.F});
        DrawLineEx(at({-5, side * 5.F}), heel, 7, trousers);
        DrawCircleV(heel, 4.3F, outline);
        DrawLineEx(at({2, side * 8.F}), at({-2 - step * side, side * 10.F}), 5, skin);
    }
    DrawLineEx(at({-4, -5}), at({-4, 5}), 10, outline);
    DrawLineEx(at({-3, -5}), at({-3, 5}), 8, undershirt);
    DrawLineEx(at({1, -6}), at({2, -3}), 2, undershirt);
    DrawLineEx(at({1, 6}), at({2, 3}), 2, undershirt);
    DrawCircleV(at({5.5F, 0}), 7, outline);
    DrawCircleV(at({6.5F, 0}), 6, skin);
    DrawCircleV(at({3.5F, 0}), 4.7F, {67, 47, 40, 255});
    DrawLineEx(at({10, -2}), at({10, 2}), 1.2F, {161, 100, 78, 255});
}

}  // namespace thiefs_road::scene
