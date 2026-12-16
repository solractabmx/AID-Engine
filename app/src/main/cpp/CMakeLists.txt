cmake_minimum_required(VERSION 3.22.1)
project(aid_engine_host LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Single source of truth: project/SDK/AIDEngine.
# From app/src/main/cpp, four parent traversals reach project/.
get_filename_component(AID_ENGINE_SDK_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../SDK/AIDEngine"
    ABSOLUTE
)

if(NOT EXISTS "${AID_ENGINE_SDK_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "AID Engine SDK not found at: ${AID_ENGINE_SDK_DIR}. "
        "Expected the central project/SDK/AIDEngine directory."
    )
endif()

if(NOT EXISTS "${AID_ENGINE_SDK_DIR}/include/core/FixedStepClock.h")
    message(FATAL_ERROR
        "AID Engine SDK is incomplete: include/core/FixedStepClock.h is missing."
    )
endif()

add_subdirectory(
    "${AID_ENGINE_SDK_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/aid_engine_sdk"
)

add_library(native-lib SHARED
    gameplay_adapter/Engine.cpp
    gameplay_adapter/BunkerAssaultGame.cpp
    gameplay_adapter/native-lib.cpp
)

# Explicit include paths on the consuming target.
# CodeAssist's native compile pipeline must see SDK headers directly,
# independently of transitive usage-requirement propagation.
target_include_directories(native-lib PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/gameplay_adapter"
    "${AID_ENGINE_SDK_DIR}/include"
    "${AID_ENGINE_SDK_DIR}/src"
)

# Fail at CMake configure time if a required public SDK header is missing.
if(NOT EXISTS "${AID_ENGINE_SDK_DIR}/include/core/FixedStepClock.h")
    message(FATAL_ERROR "Missing SDK header: include/core/FixedStepClock.h")
endif()
if(NOT EXISTS "${AID_ENGINE_SDK_DIR}/include/renderer/GLRenderer.h")
    message(FATAL_ERROR "Missing SDK header: include/renderer/GLRenderer.h")
endif()

target_compile_options(native-lib PRIVATE
    -Wall -Wextra -Wpedantic -Werror=return-type
    -fno-exceptions -fno-rtti -fno-lto
)

target_link_options(native-lib PRIVATE
    -fno-lto
    -Wl,--threads=1
    -Wl,--no-rosegment
    -Wl,--pack-dyn-relocs=none
)

# The gameplay adapter uses FPSGameState and drawFPSScene.
# The compatibility target exports AID_ENABLE_BUNKER_ASSAULT_COMPAT
# and links aid_engine_core transitively.
target_link_libraries(native-lib PRIVATE
    aid_engine_fps_compat
)
