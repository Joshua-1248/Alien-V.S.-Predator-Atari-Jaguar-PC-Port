# RE #57 R644 — Stall-gated acid escape in larger crowds

Recovery baseline: user-supplied R642. R643 is not available; this is new work, not a reconstruction of the missing revision. All source changes remain under new/multiplayer/. No changes to Jaguar code, Banana Stops, native damage, actor collision, or movement physics.

R642's moving-command emergency override was limited to three observed solids. R644 permits this existing collision-checked escape search for larger crowds only after the existing physical-stall counter records three consecutive stationary observations of requested translation. The original acid-contact gate, blocked-projection check, fail-closed saturated geometry, interaction exclusions and nonmovement actions remain intact. The threshold is a conservative policy choice, not an original Jaguar mechanic.

Verification in this workspace:
- GCC and Clang strict Release configuration/build and link of avp_pc successful (initial clean builds interrupted, resumed with the final source projection). Both executables included, mode 0755. Clang link emitted an existing-style section-type warning; no link failure.
- Nine selected fixtures passed under each compiler, including the extended eight-configuration direct test, 256/256 dynamic acid spawn escapes, 168/168 separated group escapes/arrivals and 128/128 native MovePlayer peer-cluster escape/arrival cases. New direct test checks no override at two stalled observations, legal override at three, Fire retention, and saturation rejection. The updated direct test fails against R642 at the new assertion (exit 134), as expected.
- Concentrated single-room exploratory Clang stress: 167/168 escapes, 102/168 arrivals, 7,882 contact ticks, no observed peer overlap; identical to R642. The remaining trap is NOT fixed. No claim of improved aggregate crowd performance. These tests do not simulate health damage.
- Protected source audit: 70 original files byte-identical, 41 exact compatibility delta replays, 180 forwarding files. All other source files preserved as verified by archive comparison.
- No full test suite, retail ROM gameplay, Windows, or actual health/doorway contention verification performed this revision. Prior logs retained as historical evidence, not new results.

Next: instrument the trapped actor's position, contact count, commands and observed solids to distinguish oscillation from physical standstill; investigate route recovery without reducing destination completion.
