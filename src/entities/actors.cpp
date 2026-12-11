#include "actors.h"
#include <raymath.h>

#include <algorithm>
#include <cmath>

namespace thiefs_road::scene {
namespace {

constexpr float roll_duration = .42F;

Vector2 from_angle(float angle) { return {std::cos(angle), std::sin(angle)}; }

void draw_outfit(Vector2 position, float angle, float stride, float roll, bool guard, float caught) {
    const Color coat = guard ? Color{101, 113, 131, 255} : Color{75, 96, 125, 255};
    const Color seam = guard ? Color{141, 155, 164, 255} : Color{129, 148, 178, 255};
    constexpr Color outline{33, 42, 59, 255};
    DrawEllipse(int(position.x + 2), int(position.y + 4), 15, 11, {20, 25, 39, 165});
    const float tuck = roll < 0 ? 0 : std::sin(roll * PI);
    position.y += caught * 8 - tuck * 4;
    angle += caught * 1.12F;
    const auto at = [=](Vector2 offset) { return Vector2Add(position, Vector2Rotate(offset, angle)); };
    if (tuck > .4F) {
        const float turn = std::cos(roll * 2 * PI);
        DrawCircleV(position, 12, outline);
        DrawCircleV(position, 10, coat);
        DrawCircleV(at({7 * turn, 0}), 4.7F, outline);
        DrawCircleV(at({-5 * turn, 4}), 3.8F, seam);
        return;
    }
    const float step = std::sin(stride) * 4;
    for (int side : {-1, 1}) {
        DrawCircleV(at({-9 + step * side + tuck * 4, side * 6.F}), 4.4F, outline);
        DrawCircleV(at({-2, side * 7.F}), 6.4F, coat);
    }
    DrawCircleV(at({-3, 0}), 10, outline);
    DrawCircleV(at({-1, 0}), 9, coat);
    DrawLineEx(at({-10, -5}), at({-10, 5}), 3, outline);
    DrawCircleV(at({6, 0}), 8, outline);
    DrawCircleV(at({6, 0}), 6.8F, seam);
    DrawCircleV(at({6, 0}), 5.2F, coat);
    DrawLineEx(at({10, -4}), at({10, 4}), guard ? 3 : 1.5F, outline);
    if (guard) {
        DrawLineEx(at({7, -10}), at({16, -10}), 5, outline);
        DrawCircleV(at({16, -10}), 2.4F, {255, 237, 183, 255});
    }
}

}  // namespace

void Player::reset() { *this = Player{}; }

void Player::update(Vector2 input, bool roll, float seconds, int weight, std::span<const Block> blocks) {
    _stamina = std::min(1.F, _stamina + seconds / (3.F + .1F * weight));
    if (!rolling()) {
        if (Vector2LengthSqr(input) > 0) _direction = std::atan2(input.y, input.x);
        if (roll && _stamina >= 1) {
            _stamina = 0;
            _roll_time = roll_duration;
        }
    }
    const float scale = std::max(.4F, 1.F - float(std::max(0, weight - 20)) * .02F);
    const bool tumbling = rolling();
    const float speed = tumbling ? 319.F : 155.F;
    const float elapsed = tumbling ? std::min(_roll_time, seconds) : seconds;
    const Vector2 step = Vector2Scale(tumbling ? facing() : Vector2Normalize(input), speed * scale * elapsed);
    const Vector2 previous = _position;
    _position = engine::move(_position, step, 10, blocks);
    const float moved = Vector2Distance(_position, previous);
    _stride = moved > .01F ? _stride + moved * .14F : 0;
    _roll_time = std::max(0.F, _roll_time - elapsed);
}

Vector2 Player::facing() const { return from_angle(_direction); }

void Player::draw() const { draw(0); }

void Player::draw(float caught) const {
    draw_outfit(_position, _direction, _stride, rolling() ? 1 - _roll_time / roll_duration : -1.F, false, caught);
}

void Guard::reset() { *this = Guard{}; }

Vector2 Guard::torch() const {
    return Vector2Add(_position, Vector2Rotate({16, -10}, _direction));
}

bool Guard::sees(Vector2 point, std::span<const Block> blocks) const {
    const Vector2 delta = Vector2Subtract(point, torch());
    return Vector2LengthSqr(delta) <= flashlight_range * flashlight_range &&
           Vector2DotProduct(Vector2Normalize(delta), from_angle(_direction)) >= std::cos(flashlight_angle) &&
           engine::clear(torch(), point, blocks);
}

bool Guard::update(float seconds, const Player& player, bool lit, std::span<const Block> blocks) {
    constexpr Vector2 patrol[]{{790, 566}, {754, 566}, {754, 468}, {822, 468}, {822, 566}};
    const Vector2 point = player.position();
    const float distance = Vector2Distance(_position, point);
    if (!player.rolling() && distance <= 25 && engine::clear(_position, point, blocks)) return true;

    const bool noticed = !player.rolling() && (sees(point, blocks) || (lit && distance < 104 && engine::clear(_position, point, blocks)));
    _awareness = noticed ? std::min(.32F, _awareness + seconds) : 0.F;
    if (noticed && (_mode == Mode::chase || _awareness >= .32F)) {
        _mode = Mode::chase;
        _last_seen = point;
    } else if (_mode == Mode::chase) {
        _mode = Mode::search;
        _search_time = 1.8F;
    }
    if (_mode == Mode::search && (_search_time -= seconds) <= 0) _mode = Mode::patrol;

    if (_mode == Mode::patrol && Vector2Distance(_position, patrol[_waypoint]) < 13) {
        _waypoint = (_waypoint + 1) % std::size(patrol);
    }
    const Vector2 destination = _mode == Mode::patrol ? patrol[_waypoint] : _last_seen;
    const Vector2 travel = Vector2Subtract(destination, _position);
    if (Vector2LengthSqr(travel) > 9) {
        const float turn = std::remainder(std::atan2(travel.y, travel.x) - _direction, 2 * PI);
        _direction += turn * std::min(1.F, seconds * 11);
        const float speed = _mode == Mode::chase ? 123.F : 64.F;
        const Vector2 previous = _position;
        _position = engine::move(_position, Vector2Scale(Vector2Normalize(travel), speed * seconds), 10, blocks);
        _stride += Vector2Distance(_position, previous) * .13F;
    }
    return false;
}

void Guard::draw() const { draw_outfit(_position, _direction, _stride, -1, true, 0); }

}  // namespace thiefs_road::scene
