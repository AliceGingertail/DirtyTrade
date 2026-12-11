#include "engine/viewport.h"

#include <algorithm>

namespace thiefs_road::engine {

Viewport::Viewport(int width, int height) : _canvas(LoadRenderTexture(width, height)) {
    if (ready()) SetTextureFilter(_canvas.texture, TEXTURE_FILTER_BILINEAR);
}

Viewport::~Viewport() {
    if (ready()) UnloadRenderTexture(_canvas);
}

bool Viewport::ready() const { return IsRenderTextureValid(_canvas); }

Rectangle Viewport::destination() const {
    const float window_width = static_cast<float>(GetScreenWidth());
    const float window_height = static_cast<float>(GetScreenHeight());
    const float scale = std::min(window_width / _canvas.texture.width, window_height / _canvas.texture.height);
    const float width = _canvas.texture.width * scale;
    const float height = _canvas.texture.height * scale;
    return {(window_width - width) * .5F, (window_height - height) * .5F, width, height};
}

Vector2 Viewport::to_canvas(Vector2 window_position) const {
    const Rectangle bounds = destination();
    if (bounds.width <= 0 || bounds.height <= 0) return {-1, -1};
    return {
        (window_position.x - bounds.x) * _canvas.texture.width / bounds.width,
        (window_position.y - bounds.y) * _canvas.texture.height / bounds.height,
    };
}

void Viewport::begin() const { BeginTextureMode(_canvas); }
void Viewport::end() const { EndTextureMode(); }

void Viewport::present() const {
    const Rectangle source{0, 0, static_cast<float>(_canvas.texture.width), -static_cast<float>(_canvas.texture.height)};
    DrawTexturePro(_canvas.texture, source, destination(), {}, 0, WHITE);
}

}  // namespace thiefs_road::engine
