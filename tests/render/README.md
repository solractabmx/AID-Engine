# Host render tests

Run from this directory or pass it to CMake:

```sh
cmake -S . -B build
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

The `host_stubs/GLES3/gl3.h` declarations are test-only and do not emulate a GPU. They allow CPU geometry code to compile and link in a host test process. They must never be used by the Android application target.

`render_core_smoke` tests camera/frustum helpers, LOD selection, primitive mesh generation and OBJ parsing/submeshes. `render_level_integration` tests backwards-compatible level JSON plus the new Point/Directional/Spot light and fog settings. GPU shader compilation, FBOs, EGL lifecycle and Android runtime behavior require a real GLES 3.0 Android device and are not covered here.
