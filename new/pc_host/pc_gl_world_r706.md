# R706 — Exact OpenGL foreground reuse and dirty geometry uploads

Independently authored extension of the existing project OpenGL adapter,
using system OpenGL 3.3 / GLX (https://registry.khronos.org/OpenGL/).
No external implementation copied; all existing licenses and notices stay
unchanged. No ROM, QCONV data, SDK, or driver is bundled.

The packed GL geometry mirror now compares each validated source reference
against the last successfully uploaded packet. If the dimensions and
baseline match, only the enclosing rectangle of changed RGBA16UI records
is uploaded, using GL_UNPACK_ROW_LENGTH with the full source stride. The
unpack state is restored immediately after the call. Empty differences
reuse the existing texture; changes of size or invalidated baselines use
full uploads. An incomplete pack or failed upload invalidates the baseline.
The AVFL wire, scene capture and Vulkan implementation are unchanged.

The foreground mirror caches only the last successfully uploaded bounding
rectangle. Identical dimensions, bounds and exact row contents (including
transparent holes) are required for reuse. A moved or changed rectangle
uploads as before; the scissor excludes stale pixels. Empty foreground
still draws nothing, and does not modify the retained texture. Allocation
failure disables reuse, not drawing. Both mirrors are freed on context reset.

Expanded GLX fixture: four repeat draws at different output sizes, sparse
and empty foreground, identical rectangle reuse, mutation of foreground
contents, a single source reference changed to void and restored with
exactly 8 bytes per change, malformed reference recovery, context reset,
CLUT, scanlines, vignette, crosshair and CPU readback parity. The one-record
mutation is an upload fixture only; normal packets are built and validated
from original scene data.

Retail test: user-owned canonical 4 MiB ROM, actual Alien campaign (species
4, level 14) launched via retail frontend, WASD input, native window mode,
VSync disabled, AVP_OPENGL_VERIFY_EVERY_FRAME=1, Mesa llvmpipe/Xvfb. Both
compiler runs exited normally at tick 73 with no rejected world captures or
RGB mismatches in 823 source frames. 260 of 823 foreground uploads were
skipped. One live geometry update was partial; most changed geometry in
this movement sample still spans the viewport. This is a transfer reduction,
not evidence of a physical GPU FPS gain. CPU rasterization, reference
comparison and actor/HUD compositing remain in place; direct GPU sprites
and CPU world bypass are not implemented by this revision.
