#pragma once

namespace thiefs_road {

struct Settings {
    bool wide_view{false};
    bool show_controls{true};
};

class Menu final {
public:
    bool update(Settings& settings);
    void draw(const Settings& settings, bool has_started) const;
    void reset_focus();

private:
    enum class Item { play, camera, controls };
    Item focus_{Item::play};
};

}  // namespace thiefs_road
