#pragma once

#include <raylib.h>

namespace thiefs_road::engine {

class Viewport final {
public:
    Viewport(int width, int height);
    ~Viewport();
    Viewport(const Viewport&) = delete;
    Viewport& operator=(const Viewport&) = delete;

    [[nodiscard]] bool ready() const;
    [[nodiscard]] Vector2 to_canvas(Vector2 window_position) const;
    void begin() const;
    void end() const;
    void present() const;

private:
    [[nodiscard]] Rectangle destination() const;

    RenderTexture2D _canvas;
};

}  // namespace thiefs_road::engine
