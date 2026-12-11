#include "scene.h"

#include "furnitures/furniture.h"
#include <raymath.h>

#include <algorithm>
#include <cmath>

namespace thiefs_road::scene {
namespace {

constexpr Rectangle lounge{322, 388, 656, 230};
constexpr Rectangle bedroom{322, 630, 317, 196};
constexpr Rectangle kitchen{651, 630, 327, 196};
constexpr Rectangle path{612, 253, 62, 138};
constexpr Rectangle walls[]{
    {310, 376, 302, 12}, {674, 376, 316, 12}, {310, 388, 12, 307}, {310, 759, 12, 67},
    {978, 388, 12, 62}, {978, 514, 12, 312}, {310, 826, 680, 12}, {322, 618, 139, 12},
    {517, 618, 213, 12}, {808, 618, 170, 12}, {639, 630, 12, 196},
};
constexpr Rectangle windows[]{{310, 695, 12, 64}, {978, 450, 12, 64}};
constexpr Rectangle fence[]{
    {144, 305, 462, 7}, {680, 305, 476, 7}, {144, 312, 7, 628}, {1149, 312, 7, 628}, {151, 933, 998, 7},
};

Vector2 local(Vector2 point, const Block& block) {
    const Vector2 offset = Vector2Subtract(point, {block._area.x, block._area.y});
    return block._angle == 0 ? offset : Vector2Rotate(offset, -block._angle);
}

void planks(Rectangle area, Color floor) {
    DrawRectangleRec(area, floor);
    const Color grain = ColorBrightness(floor, -.15F);
    const int left = static_cast<int>(area.x);
    const int right = static_cast<int>(area.x + area.width);
    for (int y = static_cast<int>(area.y) + 11; y < area.y + area.height; y += 11) {
        DrawLine(left, y, right, y, grain);
        for (int x = left + 8 + (y * 17) % 57; x < right; x += 69) {
            DrawLine(x, y - 10, x, y, grain);
        }
    }
}

void rug(Rectangle area, Color wool, Color thread) {
    DrawRectangleRec(area, wool);
    DrawRectangleLinesEx({area.x + 3, area.y + 3, area.width - 6, area.height - 6}, 2, thread);
    for (int y = static_cast<int>(area.y + 10); y < area.y + area.height - 8; y += 8) {
        DrawLine(static_cast<int>(area.x + 8), y, static_cast<int>(area.x + area.width - 8), y, ColorBrightness(wool, .09F));
    }
}

void draw_car(float lift) {
    constexpr Vector2 rear_top{553, 219}, rear_bottom{553, 245};
    constexpr Vector2 nose_top{682, 220}, nose_bottom{682, 244};
    DrawRectangleRounded({559, 216, 124, 41}, .3F, 8, {35, 40, 57, 255});
    for (int x : {569, 655}) {
        for (int y : {209, 250}) {
            DrawRectangle(x, y, 19, 6, {37, 46, 61, 255});
        }
    }
    const Vector2 body[]{rear_bottom, {566, 252}, {664, 252}, nose_bottom, nose_top, {664, 212}, {566, 212}, rear_top};
    DrawTriangleFan(body, 8, {165, 173, 184, 255});
    for (int i = 0; i < 8; ++i) {
        DrawLineEx(body[i], body[(i + 1) % 8], 2, {88, 100, 118, 255});
    }
    DrawRectangle(561, 218, 31, 28, {77, 87, 104, 255});
    for (int x = 563; x < 589; x += 5) {
        DrawRectangle(x, 219, 2, 26, {121, 129, 141, 255});
    }
    DrawRectangle(617, 219, 33, 26, {53, 71, 88, 255});
    DrawRectangle(643, 218, 12, 28, {99, 128, 149, 255});
    DrawRectangle(657, 220, 19, 24, {192, 198, 201, 255});
    for (int side : {-1, 1}) {
        const float reach = 9 + lift * 17;
        const float y = 232 + side * (9 + reach * .5F);
        DrawRectangleRec({598 + lift * 2, y - reach * .5F, 37, reach}, {194, 200, 206, 255});
        DrawLineEx({602, y}, {632, y}, 3, {89, 111, 131, 255});
        DrawLineEx({680, 232.F + side * 6}, {680, 232.F + side * 11}, 3, {248, 237, 191, 255});
        DrawLineEx({555, 232.F + side * 6}, {555, 232.F + side * 11}, 3, {236, 124, 119, 255});
    }
    DrawRectangle(606, 223, 23, 18, {171, 181, 190, 255});
    DrawRectangleLines(606, 223, 23, 18, {201, 208, 210, 255});
}

}  // namespace

std::array<Vector2, 4> corners(const Block& block) {
    std::array<Vector2, 4> points{{{}, {block._area.width, 0}, {block._area.width, block._area.height}, {0, block._area.height}}};
    for (Vector2& point : points) {
        point = Vector2Add(Vector2Rotate(point, block._angle), {block._area.x, block._area.y});
    }
    return points;
}

bool overlaps(Vector2 point, float radius, const Block& block) {
    const Vector2 offset = local(point, block);
    return CheckCollisionCircleRec(offset, radius, {0, 0, block._area.width, block._area.height});
}

float trace(Vector2 point, Vector2 direction, float reach, const Block& block) {
    const Vector2 origin = local(point, block);
    const Vector2 ray = block._angle == 0 ? direction : Vector2Rotate(direction, -block._angle);
    float entry = 0;
    float exit = reach;
    const auto slab = [&entry, &exit](float start, float delta, float edge) {
        if (std::abs(delta) < .00001F) {
            return start >= 0 && start <= edge;
        }
        const float first = -start / delta;
        const float second = (edge - start) / delta;
        const auto [low, high] = std::minmax(first, second);
        entry = std::max(entry, low);
        exit = std::min(exit, high);
        return entry <= exit;
    };
    return slab(origin.x, ray.x, block._area.width) && slab(origin.y, ray.y, block._area.height) ? entry : reach;
}

bool clear(Vector2 from, Vector2 to, std::span<const Block> blocks, bool walls_only) {
    const Vector2 offset = Vector2Subtract(to, from);
    const float distance = Vector2Length(offset);
    if (distance < .001F) {
        return true;
    }
    const Vector2 ray = Vector2Scale(offset, 1 / distance);
    return std::ranges::none_of(blocks, [&](const Block& block) {
        return !(walls_only && block._surface == Surface::furniture) && trace(from, ray, distance, block) < distance - .1F;
    });
}

Vector2 move(Vector2 point, Vector2 step, float radius, std::span<const Block> blocks) {
    const auto open = [&](Vector2 candidate) {
        return std::ranges::none_of(blocks, [&](const Block& block) { return overlaps(candidate, radius, block); });
    };
    if (const Vector2 horizontal{point.x + step.x, point.y}; open(horizontal)) {
        point.x = horizontal.x;
    }
    if (const Vector2 vertical{point.x, point.y + step.y}; open(vertical)) {
        point.y = vertical.y;
    }
    return point;
}

Level::Level() {
    _blocks.reserve(48);
    for (const Rectangle wall : walls) _blocks.push_back({wall, Surface::wall});
    for (const Rectangle window : windows) _blocks.push_back({window, Surface::glass});
    for (const Rectangle railing : fence) _blocks.push_back({railing, Surface::boundary});
    for (const Rectangle edge : {Rectangle{0, 55, 1300, 20}, {0, 965, 1300, 20}, {0, 75, 20, 890}, {1280, 75, 20, 890}}) {
        _blocks.push_back({edge, Surface::boundary});
    }
    for (const auto& furniture : furnishings()) _blocks.push_back({furniture._area, Surface::furniture});
    _blocks.push_back({{556, 214, 124, 36}, Surface::furniture});
    _static_count = _blocks.size();
    update_colliders();
}

void Level::reset() {
    for (auto& door : _doors) door._angle = 0;
    update_colliders();
}

void Level::update_doors(Vector2 player, float seconds) {
    for (auto& door : _doors) {
        const Vector2 center{door._hinge.x + door._width * .5F, door._hinge.y};
        const bool open = Vector2Distance(player, center) < 70;
        const float difference = (open ? PI * .5F : 0.F) - door._angle;
        door._angle += std::clamp(difference, -5.8F * seconds, 5.8F * seconds);
    }
    update_colliders();
}

void Level::update_colliders() {
    _blocks.resize(_static_count);
    for (const auto& door : _doors) {
        const Vector2 origin = Vector2Add(door._hinge, Vector2Rotate({0, -5}, door._angle));
        _blocks.push_back({{origin.x, origin.y, door._width, 10}, Surface::wall, door._angle});
    }
}

void Level::draw_floor() const {
    DrawRectangle(-700, -700, 2700, 2400, {30, 44, 57, 255});
    DrawRectangle(0, 75, 1300, 890, {45, 63, 75, 255});
    DrawRectangle(0, 103, 1300, 189, {96, 107, 122, 255});
    DrawRectangle(0, 130, 1300, 125, {60, 70, 86, 255});
    DrawRectangle(0, 128, 1300, 2, {138, 150, 155, 255});
    DrawRectangle(0, 255, 1300, 2, {138, 150, 155, 255});
    for (int x = 18; x < 1300; x += 92) DrawRectangle(x, 188, 50, 3, {176, 154, 120, 255});
    for (int x = 0; x < 1300; x += 39) {
        DrawLine(x, 108, x, 127, {76, 90, 107, 255});
        DrawLine(x, 260, x, 287, {76, 90, 107, 255});
    }
    for (int y = 142; y < 246; y += 17) DrawRectangle(756, y, 35, 7, {146, 153, 167, 255});
    DrawRectangleLinesEx({532, 213, 178, 39}, 2, {116, 123, 138, 255});
    DrawRectangle(151, 312, 998, 621, {65, 87, 93, 255});
    DrawRectangleLines(156, 318, 986, 609, {53, 76, 80, 255});
    DrawRectangle(286, 352, 728, 512, {83, 100, 105, 255});
    DrawRectangle(297, 363, 706, 490, {66, 83, 93, 255});
    DrawRectangleRec(path, {116, 128, 141, 255});
    for (int y = 262; y < 380; y += 19) DrawLine(612, y, 673, y, {83, 99, 110, 255});
    for (int i = 0; i < 310; ++i) {
        const int x = 153 + (i * 181) % 994;
        const int y = 313 + (i * 113) % 618;
        if ((x < 286 || x > 1014 || y < 352 || y > 864) && !CheckCollisionPointRec({float(x), float(y)}, path)) {
            DrawLine(x, y, x + 3 + i % 7, y - 2 - i % 3, i % 4 == 0 ? Color{80, 101, 98, 255} : Color{54, 76, 83, 255});
        }
    }
    constexpr Vector2 shrubs[]{{198, 359}, {245, 351}, {195, 514}, {231, 779}, {271, 884}, {568, 890},
                              {963, 890}, {1064, 817}, {1101, 675}, {1068, 396}, {1099, 360}, {520, 353}, {754, 346}, {789, 348}};
    for (const auto shrub : shrubs) {
        const float radius = 16 + float(int(shrub.x) % 14);
        DrawCircleV(Vector2Add(shrub, {5, 7}), radius, {37, 56, 64, 255});
        DrawCircleV(shrub, radius, {55, 87, 85, 255});
        for (int i = 0; i < 7; ++i) {
            const Vector2 offset = Vector2Rotate({radius * .55F, 0}, i * 2.4F);
            DrawCircleV(Vector2Add(shrub, offset), radius * (.26F + .03F * (i % 3)),
                        i % 2 == 0 ? Color{82, 110, 99, 255} : Color{66, 99, 93, 255});
        }
    }
    planks(lounge, {106, 87, 93, 255});
    planks(bedroom, {91, 81, 95, 255});
    DrawRectangleRec(kitchen, {91, 107, 117, 255});
    for (int x = 651; x < 978; x += 19) {
        for (int y = 630; y < 826; y += 19) {
            DrawRectangle(x + 1, y + 1, std::min(18, 977 - x), std::min(18, 825 - y),
                          ((x - 651 + y - 630) / 19) % 2 ? Color{113, 132, 145, 255} : Color{98, 117, 132, 255});
        }
    }
    rug({345, 479, 175, 109}, {115, 81, 103, 255}, {175, 120, 133, 255});
    rug({495, 743, 56, 70}, {85, 94, 120, 255}, {125, 133, 157, 255});
}

void Level::draw_objects(float gullwing) const {
    for (const auto& furnishing : furnishings()) furnishing.draw();
    for (const Rectangle wall : walls) {
        DrawRectangleRec({wall.x + 3, wall.y + 5, wall.width, wall.height}, {38, 39, 53, 255});
        DrawRectangleRec(wall, {133, 131, 151, 255});
        DrawRectangleLinesEx(wall, 2, {82, 85, 108, 255});
    }
    for (const Rectangle window : windows) {
        DrawRectangleRec(window, {80, 125, 157, 255});
        DrawRectangleLinesEx(window, 2, {138, 187, 220, 255});
        for (int y = int(window.y) + 2; y < window.y + window.height; y += 20) {
            DrawRectangle(int(window.x), y, int(window.width), 2, {190, 203, 219, 255});
        }
    }
    for (const Rectangle railing : fence) {
        DrawRectangleRec(railing, {89, 104, 117, 255});
        const bool horizontal = railing.width > railing.height;
        for (int i = 0; i < (horizontal ? railing.width : railing.height); i += 29) {
            DrawRectangleRec({railing.x + (horizontal ? i : -1), railing.y + (horizontal ? -1 : i), 9, 9},
                             {130, 136, 148, 255});
        }
    }
    for (const auto& door : _doors) {
        DrawRectanglePro({door._hinge.x, door._hinge.y, door._width, 10}, {0, 5}, door._angle * RAD2DEG, {138, 101, 96, 255});
        const Vector2 knob = Vector2Add(door._hinge, Vector2Rotate({door._width - 7, 0}, door._angle));
        DrawCircleV(knob, 3, {217, 195, 155, 255});
    }
    draw_car(gullwing);
}

}  // namespace thiefs_road::scene
