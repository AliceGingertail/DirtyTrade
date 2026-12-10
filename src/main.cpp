#include "game.hpp"

#include <cstdlib>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

int main() {
#ifdef __EMSCRIPTEN__
    // The browser calls frame() after main() has returned.
    static thiefs_road::Game game;
#else
    thiefs_road::Game game;
#endif

    if (!game.ready()) {
        return EXIT_FAILURE;
    }

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop([] { game.frame(); }, 0, false);
#else
    while (!WindowShouldClose()) {
        game.frame();
    }
#endif

    return EXIT_SUCCESS;
}
