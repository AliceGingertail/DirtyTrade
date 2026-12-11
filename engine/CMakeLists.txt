add_library(engine STATIC
    src/geometry.cpp
    src/lighting.cpp
    src/viewport.cpp
)
target_include_directories(engine PUBLIC include)
target_compile_features(engine PUBLIC cxx_std_23)
set_target_properties(engine PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(engine PUBLIC raylib)

if(BUILD_TESTING AND NOT CMAKE_CROSSCOMPILING)
    add_executable(engine-lighting-test tests/lighting.cpp)
    target_link_libraries(engine-lighting-test PRIVATE engine)
    add_test(NAME engine.aperture-light COMMAND engine-lighting-test)
endif()
