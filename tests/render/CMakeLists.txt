cmake_minimum_required(VERSION 3.16)
project(doom_render_cpu_tests LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_executable(render_core_smoke
 RenderCoreSmokeTest.cpp
 ../../app/src/main/cpp/renderer/camera/Camera3D.cpp
 ../../app/src/main/cpp/renderer/pipeline/Visibility.cpp
 ../../app/src/main/cpp/renderer/geometry/Mesh.cpp
 ../../app/src/main/cpp/renderer/assets/ObjLoader.cpp)
target_include_directories(render_core_smoke PRIVATE host_stubs ../../app/src/main/cpp)
target_compile_options(render_core_smoke PRIVATE -Wall -Wextra -Wpedantic -Werror=return-type)
enable_testing()
add_test(NAME render_core_smoke COMMAND render_core_smoke)

add_executable(render_level_integration
    RenderLevelIntegrationTest.cpp
    ../../app/src/main/cpp/world/LevelLoader.cpp
    ../../app/src/main/cpp/world/JsonLite.cpp)
target_include_directories(render_level_integration PRIVATE
    host_stubs
    ../../app/src/main/cpp)
target_compile_options(render_level_integration PRIVATE
    -Wall -Wextra -Wpedantic -Werror=return-type)
add_test(NAME render_level_integration COMMAND render_level_integration)
