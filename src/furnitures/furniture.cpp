#include "furniture.h"
#include "../scene.h"

#include <array>

namespace thiefs_road::scene {
namespace {

const Furniture furniture[]{
    {Furnishing::sofa, {346, 413, 123, 58}, {83, 83, 109, 255}},
    {Furnishing::table, {374, 508, 84, 55}, {134, 94, 88, 255}},
    {Furnishing::desk, {854, 394, 107, 46}, {115, 98, 103, 255}},
    {Furnishing::chair, {882, 449, 26, 22}, {65, 74, 88, 255}},
    {Furnishing::cabinet, {896, 554, 63, 37}, {102, 81, 90, 255}},
    {Furnishing::bed, bedroom_bed, {98, 80, 98, 255}},
    {Furnishing::cabinet, {481, 702, 36, 32}, {119, 87, 90, 255}},
    {Furnishing::cabinet, {564, 768, 58, 45}, {103, 79, 89, 255}},
    {Furnishing::fridge, {921, 649, 41, 63}, {135, 153, 158, 255}},
    {Furnishing::counter, {817, 651, 104, 35}, {88, 117, 119, 255}},
    {Furnishing::stove, {870, 777, 52, 33}, {116, 117, 132, 255}},
    {Furnishing::table, {722, 739, 104, 52}, {112, 88, 92, 255}},
    {Furnishing::chair, {759, 800, 27, 21}, {65, 86, 95, 255}},
};

}  // namespace

std::span<const Furniture> furnishings() { return furniture; }

Furniture::Furniture(Furnishing kind, Rectangle area, Color tint)
    : SolidEntity({area.x, area.y}), _kind(kind), _size{area.width, area.height}, _tint(tint) {}

engine::Block Furniture::collider() const {
    return {{_position.x, _position.y, _size.x, _size.y}, engine::sight | engine::shadow};
}

void Furniture::draw() const {
    const auto box = [this](float x, float y, float w, float h, Color color) {
        DrawRectangleRec({_position.x + x, _position.y + y, w, h}, color);
    };
    const float w = _size.x;
    const float h = _size.y;
    box(4, 7, w, h, Color{28, 27, 39, 255});
    box(0, 0, w, h, Color{36, 35, 45, 255});
    box(2, 2, w - 4, h - 4, _tint);
    box(2, 2, w - 4, 2, ColorBrightness(_tint, .22F));
    switch (_kind) {
        case Furnishing::sofa:
            box(4, 4, w - 8, 15, ColorBrightness(_tint, -.22F));
            for (int i = 0; i < 3; ++i) {
                box(14 + i * 32.F, 19, 30, h - 24, ColorBrightness(_tint, .12F));
            }
            box(18, 19, 17, 15, {133, 121, 140, 255});
            box(w - 36, 20, 17, 13, {120, 125, 152, 255});
            break;
        case Furnishing::bed:
            box(5, 7, w - 10, h - 13, {156, 155, 159, 255});
            for (float x : {11.F, 62.F}) {
                box(x, 13, 44, 23, {193, 187, 191, 255});
            }
            box(5, 42, w - 10, h - 47, {88, 71, 99, 255});
            box(5, 45, w - 10, 9, {132, 107, 136, 255});
            break;
        case Furnishing::desk:
            box(8, 7, 55, 15, {32, 43, 54, 255});
            box(11, 17, 49, 5, {121, 207, 186, 255});
            box(30, 22, 8, 4, {66, 78, 88, 255});
            box(14, 29, 45, 9, {52, 60, 72, 255});
            for (int x = 16; x < 57; x += 5) {
                box(static_cast<float>(x), 31, 3, 2, {113, 128, 136, 255});
            }
            break;
        case Furnishing::stove:
            for (float x : {.28F, .72F}) {
                for (float y : {.28F, .72F}) {
                    const Vector2 burner{_position.x + w * x, _position.y + h * y};
                    DrawCircleV(burner, 6, {36, 40, 51, 255});
                    DrawCircleLinesV(burner, 4, {83, 89, 106, 255});
                }
            }
            break;
        case Furnishing::counter:
            box(7, 5, w - 14, h - 11, ColorBrightness(_tint, .18F));
            box(41, 8, 34, 20, {38, 57, 66, 255});
            box(44, 11, 28, 14, {96, 116, 125, 255});
            box(57, 5, 2, 11, {196, 206, 208, 255});
            break;
        case Furnishing::fridge:
            box(2, h * .65F, w - 4, 2, {61, 81, 96, 255});
            box(7, 13, 3, 18, {208, 214, 211, 255});
            break;
        case Furnishing::cabinet:
            box(w * .44F, h - 7, w * .12F, 3, {192, 171, 130, 255});
            break;
        case Furnishing::table:
            DrawRectangleLinesEx({_position.x + 5, _position.y + 5, w - 10, h - 10}, 1, ColorBrightness(_tint, .14F));
            break;
        case Furnishing::chair:
            box(4, 4, w - 8, h - 8, ColorBrightness(_tint, .12F));
            break;
    }
}

}  // namespace thiefs_road::scene
