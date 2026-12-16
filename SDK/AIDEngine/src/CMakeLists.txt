cmake_minimum_required(VERSION 3.22.1)

project(aid_engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(native-lib SHARED
    core/FixedStepClock.cpp
    ai/AIController.cpp
    ai/core/AIAgent.cpp
    ai/core/AIManager.cpp
    ai/core/AIProfiles.cpp
    ai/perception/PerceptionSystem.cpp
    ai/events/AIEventBus.cpp
    ai/decision/UtilityAI.cpp
    ai/navigation/CoverSystem.cpp
    ai/Navigation.cpp
    ai/NavigationMesh.cpp
    ai/SquadCoordinator.cpp
    world/JsonLite.cpp
    world/LevelLoader.cpp
    animation/AnimationPlayer.cpp
    input/InputSystem.cpp
    player/PlayerController.cpp
    native-lib.cpp
    assets/AssetManager.cpp
    engine/Engine.cpp
    engine/TileMap.cpp
    platform/android/AndroidPlatform.cpp
    platform/android/EglContext.cpp
    renderer/Camera2D.cpp
    renderer/GLRenderer.cpp
    renderer/SpriteBatch.cpp
    renderer/TextureManager.cpp
    renderer/core/RenderCore.cpp
    renderer/camera/Camera3D.cpp
    renderer/geometry/Mesh.cpp
    renderer/assets/ObjLoader.cpp
    renderer/pipeline/Visibility.cpp
)

target_include_directories(native-lib PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/engine
    ${CMAKE_CURRENT_SOURCE_DIR}/world
    ${CMAKE_CURRENT_SOURCE_DIR}/platform/android
    ${CMAKE_CURRENT_SOURCE_DIR}/renderer
    ${CMAKE_CURRENT_SOURCE_DIR}/assets
    ${CMAKE_CURRENT_SOURCE_DIR}/animation
    ${CMAKE_CURRENT_SOURCE_DIR}/input
    ${CMAKE_CURRENT_SOURCE_DIR}/player
)

target_compile_options(native-lib PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Werror=return-type
    -fno-exceptions
    -fno-rtti
    -fno-lto
)

find_library(LOG_LIBRARY log REQUIRED)
find_library(ANDROID_LIBRARY android REQUIRED)
find_library(EGL_LIBRARY EGL REQUIRED)
find_library(GLES_LIBRARY GLESv3 REQUIRED)
find_library(ZLIB_LIBRARY z REQUIRED)

message(STATUS "AID Engine ABI: ${ANDROID_ABI}")
message(STATUS "AID Engine zlib: ${ZLIB_LIBRARY}")

# CodeAssist's on-device LLD may abort during ARM64 shared-library linking
# with tagged-pointer truncation. Disable LTO and packed dynamic relocations,
# avoid a separate read-only segment, and serialize the link to reduce LLD work.
target_link_options(native-lib PRIVATE
    "-fno-lto"
    "-Wl,--threads=1"
    "-Wl,--no-rosegment"
    "-Wl,--pack-dyn-relocs=none"
)

target_link_libraries(native-lib PRIVATE
    ${LOG_LIBRARY}
    ${ANDROID_LIBRARY}
    ${EGL_LIBRARY}
    ${GLES_LIBRARY}
    ${ZLIB_LIBRARY}
)
