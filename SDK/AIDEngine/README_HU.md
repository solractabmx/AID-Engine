# AID Engine SDK 1.0.2

Önálló C++20/OpenGL ES 3.0 motor SDK. A `aid_engine_core` CMake static library a motor általános szolgáltatásait tartalmazza.

A Bunker Assault-specifikus FPS runtime nem része ennek a core targetnek; az alkalmazás adapterrétegében található. A host alkalmazás CMake-je `add_subdirectory(SDK/AIDEngine)` hívással veszi fel a motort, majd `target_link_libraries(native-lib PRIVATE aid_engine_core)` kapcsolattal használja.

Android NDK szükséges a teljes GLES/EGL buildhez. A host build nem helyettesíti a CodeAssist eszközön végzett Android fordítást.


## AID Engine 1.0.2 renderer boundary

A játékfüggetlen `GLRenderer::drawScene(RenderScene, FrameMetrics)` API a core része. A régi FPS renderútvonal az opcionális `aid_engine_fps_compat` targetbe került. A Testbed és az Editor általános jelenet API-t használjon; a Bunker Assault kompatibilitási targetet kapcsolhat be.
