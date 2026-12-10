cmake_minimum_required(VERSION 3.24)

project(ThiefsRoad VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries")
if(EMSCRIPTEN)
    set(PLATFORM Web CACHE STRING "raylib platform" FORCE)
else()
    set(PLATFORM Desktop CACHE STRING "raylib platform" FORCE)
endif()

FetchContent_Declare(raylib
    URL https://codeload.github.com/raysan5/raylib/tar.gz/refs/tags/5.5
    URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
)
FetchContent_MakeAvailable(raylib)

add_executable(thiefs-road
    src/main.cpp
    src/game.cpp
    src/lighting.cpp
    src/room_lights.cpp
    src/menu.cpp
    src/scene.cpp
    src/yard.cpp
    src/draw_primitives.cpp
    src/entities/player.cpp
    src/entities/doors.cpp
    src/furnitures/computer_desk.cpp
    src/furnitures/furniture.cpp
)
set_target_properties(thiefs-road PROPERTIES
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
target_link_libraries(thiefs-road PRIVATE raylib)

if(EMSCRIPTEN)
    set_target_properties(thiefs-road PROPERTIES SUFFIX ".html")
    set(web_shell "${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html")
    target_link_options(thiefs-road PRIVATE "SHELL:--shell-file \"${web_shell}\"")
    set_property(TARGET thiefs-road APPEND PROPERTY LINK_DEPENDS "${web_shell}")

    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_custom_target(run-web
        COMMAND "${Python3_EXECUTABLE}" "${EMSCRIPTEN_ROOT_PATH}/emrun.py"
                --no-emrun-detect --hostname 127.0.0.1 --port 8080 "$<TARGET_FILE:thiefs-road>"
        DEPENDS thiefs-road
        USES_TERMINAL
        VERBATIM
    )
endif()
