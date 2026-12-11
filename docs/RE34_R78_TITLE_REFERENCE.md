# RE #34 R78 — Jaguar title timeline, ROM-derived waits and PC replay

Baseline: R77. Authoritative input: the owner's 4,194,304-byte retail `AVP.jag`,
SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`.
Original TOM/OP reference: Atari Jaguar Technical Reference Manual Rev. 8,
plus original reconstructed 68000 title routines and the unmodified cartridge.
Private inputs are **not** distributed; the machine-model trace and prior audit
are in `AVP_RE34_TITLE_HARDWARE_RESEARCH.zip` / `AVP_RE34_TITLE_HARDWARE_ROM_AUDIT.md`.

## What was confirmed

Retail `$01F118` calls `$01FA3A` to run the native title. Its ALIEN GPU
job updates progress `$7FB4` through 35 phases, and the CPU stamps the
finished FILES 205 mark into three buffers. A distinct GPU job prepares the
large PREDATOR before paired `Update2` calls advance `$7FB8` by two (odd
phases 1..33) to 35. The retail CPU then calls `$01F05E` `Pause()` with
**30** at `$01FC08` and **260** at `$01FC98` through `$4BF2C`. These
are authentic ROM-authored waits. `Pause()` can be interrupted by Jaguar
Fire A/B/C. The original final GPU job starts at `$01FCEE`.

The prior R77 32-VBlank 'background before ALIEN' overlay is not supported
by this sequence. Its background-first ordering is contradicted by the
reference-machine's object-list and rendered fields.

The actual recovered native reference machine (68000 + GPU + OP) produces
these events, numbered from cartridge entry, using no input:

| Model field | First visual/control event | R78 title-local field |
|---:|---|---:|
| 314 | title OP published | 0 |
| 317 | first ALIEN segment visible against black | 3 |
| ~346–361 | background fills during ALIEN progression | ~32–47 |
| 386 | ALIEN phase 35 | 72 |
| 388 | independent PREDATOR GPU job | 74 |
| ~400–480 | large PREDATOR progressively appears | ~86–166 |
| 488 | PREDATOR odd-phase Update2 begins | 174 |
| 506 | PREDATOR reaches phase 35 | 192 |
| ~509 | permanent logo/hide transition | ~195 |
| ~539 | legal text appears | ~225 |
| 796 | final GPU job begins | 482 |
| ~807 | title-to-menu handoff after final job | ~493 |

**Interpretation boundary:** these are measurements from the project's
software Jaguar reference machine, NOT captured certified physical Jaguar
fields. Its scheduler, contention and timing can differ from a real console.
The *timers and operations* named above are verified original ROM code;
the initial 313-field cold-black host interval and approximately 493-field
PC presentation are **model-derived approximations**, not original numeric
CPU timer constants. Do not convert them into claims of hardware exactness.

## R78 implementation

- `include/pc/pc_title_reference.h`: titles-only modeled boundaries and a
  60-Hz deadline arithmetic helper. **No ROM assets or pixel data.**
- `src/platform/pc/pc_main.c`: replace the unverified 60-field cold-black
  delay with 313 modeled black fields; retained only for first ROM-backed
  non-diagnostic boot. Fresh titles after gameplay do not repeat boot-black.
- `src/game/main_game.c`: `#ifdef AVP_PC_HOST` title splash playback for
  493 fields instead of the old 141-field placeholder; original C build
  without that definition stays at 141. The PC host tests the same Jaguar
  input mask `0x22002000` during the original 30- and 260-tick waits, jumps
  only the frontend presentation clock on Fire, and automatically enters
  `MTEST(AVP_MJP_TITLE)` without an invented extra Fire gate.
- `src/jaguar/avp_gpu/frontend_renderer.c`: PC-only mode
  `AVP_PC_REFERENCE_TITLE_TIMING` shows ALIEN on black, transitions the
  illustrated title, prepares the oversized PREDATOR, applies original
  `Update`/`Update2` integer pose equations, retains real FILES 205/232
  stamps and FILES 233 legal bitmap, then preserves the existing title-menu
  dimming/selection. The older presentation path remains compiled for
  historical standalone tests.
- `src/platform/pc/pc_runtime.c`: only the active TITLE splash uses a 60-Hz
  deadline to avoid compounding render time with a full 16.7-ms post-render
  sleep. No game tick is discarded. Other MJP scenes, gameplay, multiplayer,
  Map Maker, input timing and music scheduling retain their old paths.

**Remaining visual approximation:** the original GPU fills/composes its
background and oversized PREDATOR through cartridge-loaded GPU programs and
Blitter writes. R78 still uses host fade/composition approximations for
these *intermediate image pixels*, not native GPU instruction playback.
The numeric transition boundaries are much better supported than R77, but
R78 does not assert pixel- or cycle-perfect playback. The final title
frame remains sourced entirely from the user's retail cartridge. Physical
Jaguar or BigPEmu frame comparison is needed for remaining parity work.

## Reproducible verification

`python3 tools/audit_retail_title_waits_r78.py --rom /private/AVP.jag`
checks the full SHA-256 and the 68000 instruction sites for the 30/260
waits. That audit is read-only and outputs no ROM bytes.

The two new C tests check simulated ALIEN/background/PREDATOR/legal
boundaries and the two original Fire-interruptible waits. A separate test
checks 60-Hz deadline arithmetic and stale-clock resynchronization. GCC and
Clang strict Release game builds, focused regressions and ASan/UBSan test
passes are reported in the release notes.

## Rights and distribution

The game, retail ROM, JagPEG graphics, SDK, hardware documentation and
reference footage remain owned by their respective rights holders. No ROM,
GPU binary, extracted images, screenshots, video, SDK, BigPEmu executable,
wave-ROM or generated cache is bundled. This patch adds no external runtime
library and does not alter existing project LICENSE, PROVENANCE, CREDITS or
THIRD_PARTY_NOTICES (including Musashi and SoftFloat terms). The historically
inherited optional prototype-derived texture content remains subject to its
previous separate rights/provenance warning; this work grants no license to it.
