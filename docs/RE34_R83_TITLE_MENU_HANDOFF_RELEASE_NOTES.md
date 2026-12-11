# Alien vs Predator (Atari Jaguar) — RE #34 / R83
## Title background/menu handoff alignment correction

**Parent:** R82. **Scope:** PC-only title/credits artwork compositing. No
original gameplay logic, timing, music, controls, Musashi config, VR or Map
Maker behavior changed.

### Bug and original behavior

The R82 original-ROM title raster was correctly placed in PC frontend rows
14..253. When the automatic title dim completed, the ordinary PC MJP menu
renderer drew the same FILES 208 320x280 background and two title wordmarks
at rows 0..239. The display scaler always reads rows 14..253. The change
between raster sources therefore skipped the background's first 14 lines,
creating the observed title-image vertical jump. Original Jaguar Make_TLi
anchors the title BITOBJ at video VDB/OP YPOS=$1c; the menu dims that same
picture in place and does not shift its object origin.

### Fix

The PC framebuffer's completed title artwork plane (backdrop, logos, legal
art and original RGB16 dim) now enters the staging aperture at rows 14..253,
including fallback presentations. Existing PC menu selection lettering is
applied *after* alignment and keeps its authored coordinates. Credits reuse
the same aligned title plane, with credit text likewise unchanged. This is a
presentation memory-layout fix, **not** a shift to original Jaguar OP YPOS.

### Verification

- Strict GCC and Clang Release `avp_pc` builds: PASS.
- GCC no-reference fallback `avp_pc` build: PASS.
- New R83 76,800-pixel title-to-menu aperture continuity (original RGB16
  source, full brightness, 3-pass fade, Credits) plus SELECT CHARACTER glyph
  placement and native 320x240 unchanged: PASS under GCC and Clang.
- R83 C99 historical-suite test invocation: PASS (GCC).
- New R83 test ASan + UBSan: PASS (GCC and Clang).
- R82 private-ROM Jaguar reference title model: 998,400/998,400 pixels
  across 13 fields, PASS (GCC and Clang), proving native path unchanged.
- Focused legacy title/frontend/OP positioning tests: PASS (GCC and Clang).
- Map Maker 841, AMP 94, native door-flow 42: PASS per compiler.
- Real retail-ROM `avp_pc` Xvfb boot: resources loaded and title frontend
  entered; externally interrupted for bounded smoke testing. Automated
  screenshot capture failed, so a manual physical-hardware A/B is NOT claimed.
- Complete historical test suite and real physical Jaguar A/B: NOT VERIFIED.

### Source provenance and distribution

Changes are limited to `src/jaguar/avp_gpu/frontend_renderer.c`, new R83
regression, test registration in CMake and `tests/run_tests.sh`, and R83
readme. ROM SHA-256 for private verification:
`b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`.
No retail ROM, commercial game assets, private screenshots or SDK docs are
included. Prior licenses, credits, notices, source history and Musashi MIT
attribution remain intact. No new third-party dependency.

### Delivery

Full source, both strict Linux GCC/Clang binaries, clean R82→R83 patch, notes,
checksums and one consolidated bundle. **R83 is the new baseline.**
Map Maker improvements remain the next independent task.
