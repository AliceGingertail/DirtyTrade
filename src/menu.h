#pragma once

#include <raylib.h>

namespace thiefs_road {

struct Settings {
    bool _wide_view{false};
    bool _show_controls{true};
    bool _lighting{true};
};

class Menu final {
public:
    bool update(Settings& settings, bool lighting_available, Vector2 mouse);
    void draw(const Settings& settings, bool has_started, bool lighting_available, Vector2 mouse) const;
    void reset_focus();

private:
    enum class Item { play, camera, controls, lighting };
    Item _focus{Item::play};
};

}  // namespace thiefs_road
