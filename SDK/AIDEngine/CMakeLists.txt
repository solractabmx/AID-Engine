cmake_minimum_required(VERSION 3.22.1)
project(AIDEngineSDK VERSION 1.0.2 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_library(aid_engine_core STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/AIController.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/Navigation.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/NavigationMesh.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/SquadCoordinator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/core/AIAgent.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/core/AIManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/core/AIProfiles.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/decision/UtilityAI.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/events/AIEventBus.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/navigation/CoverSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ai/perception/PerceptionSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/animation/AnimationPlayer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/assets/AssetManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/FixedStepClock.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/engine/TileMap.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/input/InputSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/android/AndroidPlatform.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/android/EglContext.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/player/PlayerController.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/Camera2D.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/GLRenderer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/SpriteBatch.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/TextureManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/assets/ObjLoader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/camera/Camera3D.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/core/RenderCore.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/geometry/Mesh.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/pipeline/Visibility.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/world/JsonLite.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/world/LevelLoader.cpp
)
target_include_directories(aid_engine_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(aid_engine_core PRIVATE -Wall -Wextra -Wpedantic -Werror=return-type -fno-exceptions -fno-rtti -fno-lto)
find_library(LOG_LIBRARY log REQUIRED)
find_library(ANDROID_LIBRARY android REQUIRED)
find_library(EGL_LIBRARY EGL REQUIRED)
find_library(GLES_LIBRARY GLESv3 REQUIRED)
find_library(ZLIB_LIBRARY z REQUIRED)
target_link_libraries(aid_engine_core PUBLIC ${LOG_LIBRARY} ${ANDROID_LIBRARY} ${EGL_LIBRARY} ${GLES_LIBRARY} ${ZLIB_LIBRARY})

# Optional Bunker Assault compatibility renderer. The core target never compiles
# or exports FPSGameState / drawFPSScene.
add_library(aid_engine_fps_compat STATIC src/gameplay/BunkerAssaultRenderer.cpp)
target_include_directories(aid_engine_fps_compat PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(aid_engine_fps_compat PUBLIC AID_ENABLE_BUNKER_ASSAULT_COMPAT=1)
target_compile_options(aid_engine_fps_compat PRIVATE -Wall -Wextra -Wpedantic -Werror=return-type -fno-exceptions -fno-rtti -fno-lto)
target_link_libraries(aid_engine_fps_compat PUBLIC aid_engine_core)
