# R721: native platform adapter split

The common renderer remains GLSL 330 Core. Platform bind/unbind/swap/interval/close operations are separate from presentation and world drawing. Linux GLX retains its previous drawable and error-trap handling. Windows WGL uses a private child HWND with CS_OWNDC, leaving the game's GDI window and pixel format untouched; system DLL entry points are loaded on demand, including rejection of invalid WGL proc-address sentinels. A temporary legacy context is used to discover the ARB core-profile creation API, and deleted after a 3.3 Core context is current. No GL loader or SDK implementation is copied. GDI is used for host overlays (including FPS, F12, and multiplayer), unsupported contexts and submission failures. Windows source-world rendering is not enabled by this revision. If a Windows build encounters an issue with the experimental WGL branch, configure the game with `-DAVP_BUILD_WGL=OFF` to retain the pre-R721 GDI-only behavior. The window is not made a keyboard focus target; actual input and resize behavior must be verified on Windows.

A Cocoa adapter prototype uses the system OpenGL framework, 4.1 Core and an NSOpenGLView child without ARC, on the main thread. It opts out of Retina backing for the first diagnostic (1 framebuffer pixel per point), so high-DPI native rendering is pending. OpenGL is deprecated on macOS; keep the shared API subset at 3.3 and retain software fallback. The main game build still excludes Apple: no native macOS app/window/input/audio host or game executable is delivered. Native macOS game integration, Intel/Apple Silicon and real hardware tests are outstanding. The Windows and Cocoa branches are not compiled or run in the Linux environment; do not advertise them as verified.

## Standalone diagnostics (no ROM)

From SOURCE, on a logged-in native desktop, with CMake and a supported compiler:

```
cmake -S new/pc_host/tests/opengl_native_r721 -B build-gl-native -DCMAKE_BUILD_TYPE=Release
cmake --build build-gl-native --config Release
ctest --test-dir build-gl-native -C Release --output-on-failure
```

Use MinGW-w64 GCC or compatible Clang with Windows headers on Windows; use Apple's Clang and Xcode command-line tools on macOS; Linux needs X11 development libraries. A native test returns 77 if the required driver/core context is unavailable on Windows or macOS; CTest records a skip rather than a pass. Windows test compares RGB readback, hides the child for GDI and recreates the context. Cocoa test compares RGB readback, hides the child and recreates the context. Neither native test has been executed here. On Linux run under a real X server or Xvfb; the older standalone test accepts an argument for the explicit no-GLX fallback fixture.

## Provenance

Independently authored for this project. Public API specifications consulted; no external source copied or bundled. Existing license files and attribution are unchanged. Runtime uses platform-provided graphics libraries. See Khronos OpenGL Registry (https://registry.khronos.org/OpenGL/), WGL core context documentation (https://wikis.khronos.org/opengl/Creating_an_OpenGL_Context_(WGL)), and Apple OpenGL Profiles (https://developer.apple.com/documentation/appkit/opengl-profiles), swap interval (https://developer.apple.com/documentation/appkit/nsopenglcontext/parameter/swapinterval?language=objc), and high-resolution backing (https://developer.apple.com/library/archive/documentation/GraphicsImaging/Conceptual/OpenGL-MacProgGuide/EnablingOpenGLforHighResolution/EnablingOpenGLforHighResolution.html).
