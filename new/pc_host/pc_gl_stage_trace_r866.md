# R866: cold direct OpenGL submission stage trace

R865's 17,500.282 ms total covered CPU preparation, renderer resource creation,
GPU work submission and swap. Its 60.2 MiB artwork count did not prove the
buffer upload was the cause. R866 adds opt-in CPU wall-clock checkpoints to
the existing GLX/WGL direct renderer and shared final compositor.

Enable the existing in-game diagnostics recorder with Frame pacing / timings
selected. Reproduce the freeze from a newly started game. Open the
`diagnostics.log` next to the executable and search for `OpenGL stages R866`.
By default the trace covers cold direct-program/compositor attempts. For a
warm-path issue, start `AVP_GL_TRACE_ALL=1 ./avp_pc` with timings selected;
this deliberately verbose setting flushes every stage of every eligible
attempt, so turn it off after collecting a short reproduction.

Every line records the completed CPU stage and the next stage about to run.
The last `begin` label identifies the last entered stage even if that stage
never returns. A long interval around a GL API can also reflect deferred work
from earlier commands. These CPU intervals are not GPU timer measurements.
No `glFinish`, blocking query, deliberate readback, shader change, texture
quality change or second renderer has been introduced. The extra file flushes
can affect the measured time; do not use tracing for performance benchmarks.
The swap interval shown includes the menu-overlay check (and is a no-op for
individual local multiplayer views; the outer multiplayer swap is not traced).

Tests: the standalone ROM-free `new/pc_host/tests/test_gl_stage_trace_r866.c`
checks disabled and masked tracing, simulated 17.5-second timing, rejection
cleanup and visibility to an independent file reader before completion.
