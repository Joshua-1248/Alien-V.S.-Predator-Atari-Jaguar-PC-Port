# Atari Jaguar Alien vs Predator — RE #37 / R120

Baseline: the complete, verified R119 source. This revision changes the PC-only multiplayer spycam/presentation/audio adapters, not the retail Jaguar actor physics or weapon instructions.

## Fixes

1. **Dying spectator targets:** The native saved `player_dead`, `player_energy`, `game_over`, and PC-owned life-fade state exclude a remote subject. Retarget to the next eligible actor in the same cyclic ring, falling back to the viewer's own character only if necessary. Recheck after each original game tick and before each presented frame. The input bindings remain `Spy Next Player` / `Spy Previous Player`, with the original self-return behavior.
2. **Smooth first-person weapon presentation:** R119 rendered the observed actor's *current* original weapon overlay but compared it to the *viewer's* previous overlay snapshot. This breaks interpolation across actors and especially bots without independent GPU renderers. R120 captures the original weapon overlay pose for each of 20 native actors before its 10-Hz simulation step, temporarily copies the subject's previous pose into the viewer's visual GPU state, and restores the viewer's old history after the render. The overlay interpolator now uses its own validity bit rather than a viewer-world snapshot flag. No early weapon/gameplay commands are executed.
3. **Spied player's audio perspective:** Each active on-screen listener follows the observed actor's exact original level, XY coordinates, and heading. Spatial mixing gives a currently spied subject's own effects full near-field feedback, including slots P17-P20, and attenuates the viewer's own effects when heard remotely. While any viewport is spying, all participating actor effects are spatialized, not just bot voices. Shared ambient sound uses displayed viewport levels; when viewports show different levels, the pre-existing single-voice Sub-Level fallback is preserved. The underlying Jaguar DSP synthesis, effect selection, weapons, and music stay unchanged.

## Verification

- GCC and Clang Release built from the same complete R120 source with `-DAVP_BUILD_JAG_REFERENCE=ON` and `-DAVP_BUILD_LOCAL_MULTIPLAYER=ON`.
- **20 unit/regression executables passed with each compiler**, including spycam, positional sound, waveform proximity, 20-actor world, deathmatch, bot AI, cheat/settings and alarm tests.
- ROM-backed native Jaguar title test: **998,400 / 998,400** reference pixels across 13 video fields under both compilers.
- Native Jaguar title rewind/replay test passed with both compilers.
- Live retail-ROM spycam smoke tests: GCC P1→P2→P1 and Clang P1→P2→P1 with F2 Spycam keybinding setup both passed in virtual X11.
- Original retail ROM SHA-256: `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`. Not distributed.
- Native linker symbols `m68k_execute` and `avp_pc_title_native_create` present in both binaries.

## Limits

Automated death-target exclusion, interpolation-source handling, and spatial mixing rules are covered. Hands-on listening and live death-to-new-player transitions in an extended multi-player match are not certified by these tests. Shared stereo and music remain a single audio device / soundtrack for split screen. No copyrighted ROM, JERRY jagwave ROM, or game audio assets are distributed.

## Files

- `LINUX/avp_pc` — GCC Linux release executable
- `LINUX/avp_pc_clang` — Clang Linux release executable
- `SOURCE/` — complete R120 native PC port source
- `PATCHES/AVP_RE37_R119_TO_R120_SPYCAM_DEATH_SMOOTH_AUDIO.patch` — minimal diff from R119
