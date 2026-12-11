#include "menu.h"

#include "scene.h"

#include <array>

namespace thiefs_road {
namespace {

constexpr Color ink{10, 15, 25, 255};
constexpr Color paper{232, 240, 240, 255};
constexpr Color muted{151, 174, 193, 255};
constexpr Color accent{103, 226, 195, 255};
constexpr Color border{48, 69, 87, 255};

constexpr int panel_x = 640;
constexpr Rectangle play_button{36, 397, 270, 56};
constexpr Rectangle camera_row{664, 176, 272, 64};
constexpr Rectangle controls_row{664, 252, 272, 64};
constexpr Rectangle lighting_row{664, 328, 272, 64};

struct Building {
    int _x;
    int _width;
    int _height;
};

constexpr std::array distant{
    Building{0, 48, 126}, Building{43, 42, 97}, Building{79, 54, 152},
    Building{129, 35, 101}, Building{162, 51, 135}, Building{207, 42, 172},
    Building{244, 44, 131}, Building{284, 54, 116}, Building{333, 49, 171},
    Building{377, 51, 195}, Building{423, 37, 143}, Building{457, 47, 166},
    Building{502, 54, 126}, Building{549, 39, 195}, Building{584, 56, 166},
};
constexpr std::array foreground{
    Building{0, 50, 76}, Building{45, 59, 106}, Building{97, 40, 65},
    Building{132, 65, 88}, Building{193, 40, 56}, Building{229, 65, 127},
    Building{289, 47, 83}, Building{332, 61, 110}, Building{387, 68, 148},
    Building{450, 41, 101}, Building{489, 63, 130}, Building{547, 45, 88},
    Building{585, 55, 134},
};

void draw_skyline(int height) {
    DrawRectangleGradientV(0, 0, panel_x, height, {12, 21, 43, 255}, {60, 75, 110, 255});
    for (int i = 0; i < 69; ++i) {
        const int x = (29 + 113 * i) % panel_x;
        const int y = 16 + (43 + 83 * i) % 310;
        const int size = 1 + (i % 9 == 0);
        DrawRectangle(x, y, size, size, Fade(paper, 0.19F + 0.15F * (i % 4)));
    }

    constexpr Vector2 moon{472.0F, 160.0F};
    DrawCircleGradient(472, 160, 139.0F, Fade({136, 179, 218, 255}, 0.32F), BLANK);
    DrawCircleV(moon, 72.0F, {211, 227, 236, 255});
    DrawCircle(446, 139, 16.0F, {197, 216, 228, 255});
    DrawCircle(492, 183, 20.0F, {202, 220, 232, 255});
    DrawCircle(460, 181, 7.0F, {189, 210, 224, 255});
    DrawCircle(489, 128, 9.0F, {203, 222, 233, 255});
    DrawRectangleGradientH(337, 194, 279, 2, BLANK, Fade(paper, 0.25F));
    DrawRectangleGradientH(365, 202, 231, 1, BLANK, Fade(paper, 0.19F));

    const int horizon = height - 31;
    for (const auto& building : distant) {
        const int top = horizon - building._height;
        DrawRectangle(building._x, top, building._width, building._height,
                      {32, 46, 67, 255});
        DrawRectangle(building._x + building._width / 4, top - 8,
                      building._width / 2, 8, {32, 46, 67, 255});
    }

    for (const auto& building : foreground) {
        const int top = height - building._height;
        DrawRectangle(building._x, top, building._width, building._height, ink);
        if (building._height > 100) {
            DrawRectangle(building._x + 7, top - 7, building._width - 14, 7, ink);
            DrawRectangle(building._x + building._width / 2, top - 19, 2, 14, ink);
        }
        for (int column = 9; column < building._width - 6; column += 12) {
            for (int row = 13; row < building._height - 8; row += 16) {
                if ((building._x + column * 7 + row * 3) % 19 < 5) {
                    DrawRectangle(building._x + column, top + row, 3, 5,
                                  {157, 130, 94, 255});
                }
            }
        }
    }
}

void draw_setting(Rectangle bounds, const char* label, const char* value, bool focused, Vector2 mouse) {
    const bool highlighted = focused || CheckCollisionPointRec(mouse, bounds);
    DrawRectangleRec(bounds, highlighted ? Color{29, 48, 63, 255} : Color{22, 35, 50, 255});
    DrawRectangleLinesEx(bounds, 1, highlighted ? accent : border);
    DrawText(label, static_cast<int>(bounds.x) + 14, static_cast<int>(bounds.y) + 23, 18, paper);
    const int value_width = MeasureText(value, 16);
    const int value_x = static_cast<int>(bounds.x + bounds.width) - value_width - 14;
    DrawText(value, value_x, static_cast<int>(bounds.y) + 24, 16, accent);
}

}  // namespace

bool Menu::update(Settings& settings, bool lighting_available, Vector2 mouse) {
    if (IsKeyPressed(KEY_TAB)) {
        const bool backwards = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        const int count = lighting_available ? 4 : 3;
        const int offset = backwards ? count - 1 : 1;
        _focus = static_cast<Item>((static_cast<int>(_focus) + offset) % count);
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mouse, play_button)) {
            return true;
        }
        if (CheckCollisionPointRec(mouse, camera_row)) {
            _focus = Item::camera;
            settings._wide_view = !settings._wide_view;
        }
        if (CheckCollisionPointRec(mouse, controls_row)) {
            _focus = Item::controls;
            settings._show_controls = !settings._show_controls;
        }
        if (lighting_available && CheckCollisionPointRec(mouse, lighting_row)) {
            _focus = Item::lighting;
            settings._lighting = !settings._lighting;
        }
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        switch (_focus) {
            case Item::play: return true;
            case Item::camera: settings._wide_view = !settings._wide_view; break;
            case Item::controls: settings._show_controls = !settings._show_controls; break;
            case Item::lighting: settings._lighting = !settings._lighting; break;
        }
    }
    return false;
}

void Menu::draw(const Settings& settings, bool has_started, bool lighting_available, Vector2 mouse) const {
    draw_skyline(scene::height);
    DrawRectangleGradientH(0, 225, 490, 232, Fade(ink, 0.61F), BLANK);
    DrawText("THIEF'S", 34, 237, 74, paper);
    DrawText("ROAD", 34, 308, 74, paper);

    const bool play_hovered = CheckCollisionPointRec(mouse, play_button);
    DrawRectangleRec(play_button, play_hovered ? paper : accent);
    if (_focus == Item::play) {
        DrawRectangleLinesEx({32, 393, 278, 64}, 1, accent);
    }
    DrawText(has_started ? "RESUME" : "START GAME", 53, 417, 20, ink);
    DrawText(">", 271, 416, 21, ink);

    DrawRectangle(panel_x, 0, scene::width - panel_x, scene::height, {15, 25, 38, 255});
    DrawLine(panel_x, 0, panel_x, scene::height, border);
    DrawText("SETTINGS", 664, 105, 30, paper);
    DrawLine(664, 152, 936, 152, border);
    draw_setting(camera_row, "CAMERA", settings._wide_view ? "WIDE" : "STANDARD",
                 _focus == Item::camera, mouse);
    draw_setting(controls_row, "CONTROL HINTS", settings._show_controls ? "ON" : "OFF",
                 _focus == Item::controls, mouse);
    const char* lighting_value = settings._lighting ? "ON" : "OFF";
    draw_setting(lighting_row, "LIGHTING", lighting_available ? lighting_value : "UNAVAILABLE",
                 _focus == Item::lighting, mouse);
#ifndef __EMSCRIPTEN__
    DrawText("F11  Fullscreen", 664, scene::height - 65, 14, muted);
#endif
    DrawText("TAB  Select   /   ENTER  Confirm", 664, scene::height - 42, 14, muted);
}

void Menu::reset_focus() {
    _focus = Item::play;
}

}  // namespace thiefs_road
