#include "window.h"

namespace thiefs_road::scene {

Window::Window(Rectangle frame, Vector2 outward)
    : SolidEntity({frame.x, frame.y}), _size{frame.width, frame.height}, _outward(outward) {}

Rectangle Window::frame() const { return {_position.x, _position.y, _size.x, _size.y}; }

engine::Block Window::collider() const { return {frame(), engine::sight | engine::interaction}; }

Rectangle Window::pane(int number) const {
    constexpr float border = 2;
    const bool horizontal = _outward.y != 0;
    const float width = ((horizontal ? _size.x : _size.y) - border) / pane_count;
    const float start = border + number * width;
    if (horizontal) {
        return {_position.x + start, _position.y + border, width - border, _size.y - 2 * border};
    }
    return {_position.x + border, _position.y + start, _size.x - 2 * border, width - border};
}

std::array<engine::Aperture, Window::pane_count> Window::apertures() const {
    std::array<engine::Aperture, pane_count> result{};
    // Launch from the room side. The exterior wall can shade the opening at grazing angles.
    constexpr float inset = .1F;
    for (int i = 0; i < pane_count; ++i) {
        const Rectangle glass = pane(i);
        if (_outward.y != 0) {
            const float edge = _outward.y > 0 ? _position.y - inset : _position.y + _size.y + inset;
            result[i] = {{glass.x, edge}, {glass.x + glass.width, edge}, _outward};
        } else {
            const float edge = _outward.x > 0 ? _position.x - inset : _position.x + _size.x + inset;
            result[i] = {{edge, glass.y}, {edge, glass.y + glass.height}, _outward};
        }
    }
    return result;
}

void Window::draw() const {
    DrawRectangleRec(frame(), {70, 99, 121, 255});
    DrawRectangleLinesEx(frame(), 1, {119, 152, 174, 255});
    for (int i = 0; i < pane_count; ++i) {
        const Rectangle glass = pane(i);
        DrawRectangleRec(glass, {86, 132, 165, 255});
        if (_outward.y != 0) {
            DrawRectangleRec({glass.x, glass.y + 1, glass.width, 2}, {148, 185, 204, 255});
        } else {
            DrawRectangleRec({glass.x + 1, glass.y, 2, glass.height}, {148, 185, 204, 255});
        }
    }
}

}  // namespace thiefs_road::scene
