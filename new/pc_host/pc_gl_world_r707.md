# R707 — Exact SIMD foreground extraction

Independently authored SSE2 intrinsic implementation (system compiler headers;
no external implementation copied). Existing license and third-party notices
unchanged. Four unaligned XRGB pixels are compared at a time; high bytes are
ignored, changed pixels retain their final RGB with alpha FF, unchanged pixels
are zero. Exact row counts and inclusive/exclusive bounds are reduced into the
same global coverage cap. Scalar tail and non-SSE2 implementation retained.
No native sprite blending, geometry, original gameplay, or fallback changes.

AUDIT/R707/overlay-differential.sh builds the differential fixture using the
included unmodified R706 overlay reference. Both compilers and forced scalar
paths pass 20,650 comparisons each. Benchmark is synthetic isolated foreground
extraction, not GPU or gameplay FPS. Retail ROM runs entered Alien campaign and
matched the first source-world GPU readback, but the external harness timed out
and terminated both games before normal shutdown and frame-count summaries.
No completed retail test or physical GPU performance claim.
