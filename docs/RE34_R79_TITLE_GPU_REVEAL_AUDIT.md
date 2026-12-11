# Alien vs Predator (Atari Jaguar) — RE #34 R79 title GPU reveal audit

**Base:** R78. **Focus:** PC frontend's *intermediate* title-image brightness envelopes. The retail cartridge's 68000 and GPU RISC instructions are not modified.

## Evidence and provenance

The private, user-supplied canonical 4-MiB retail `AVP.jag` (SHA-256
`b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`)
was run under the existing original-code Jaguar reference machine (`jagref`),
using **570 fields captured every 6 fields** with no input. Independent GCC
and Clang reference builds produced **95 byte-identical PPM fields**.
The numeric analyzer `tools/audit_retail_title_envelopes_r79.py` uses only
standard-library Python and the locally generated PPM files; neither the
ROM nor those extracted/reference-rendered image frames is redistributed.

The CPU wait sites at `$01FC08` (30 VBlanks) and `$01FC98` (260 VBlanks), and
FILES 236/237's exact original object-buffer bindings, were reverified
against the same ROM with the existing R78/title-buffer audit scripts.

### Background brightness

The following scalar is a least-squares RGB brightness measurement against
reference field 396, sampling an Alien-logo-free image region (x 0–149,
y 100–189) in the original 320-wide reference scanout:

| Reference field | 348 | 354 | 360 | 366 | 372 | 378 | 384 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Observed ratio | 0.000 | 0.109 | 0.332 | 0.505 | 0.694 | 0.781 | 0.999 |

R78 had set full brightness at **title-local field 47 (model field 361)**,
while the background remained noticeably dim in the reference. R79 uses a
model-measured **local 35–72** brightness envelope (model fields ~349–386)
instead of 32–47. That remains a 16-level RGB16 host approximation; it does
not yet duplicate the GPU's per-pixel/scanline write order.

### Large PREDATOR brightness

We measured the red title's contribution within y 105–179, using model
field 396 as the *unmarked* background and field 468 as the final full-size
logo. This comparison establishes a **non-monotonic** two-wave reveal:

| Model field | 408 | 420 | 426 | 432 | 438 | 444 | 450 | 456 | 462 | 468 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Normalized contribution | .134 | .320 | .258 | .145 | .128 | .240 | .446 | .664 | .862 | 1.000 |

R78's straight 44-field increasing opacity is inconsistent with the
original model. R79 replaces it with 13 measured six-field **Q4**
interpolation knots at local fields 82,88,...,154, followed by the
previously established original integer `Update2` positions at field 174.
The final source images continue to be sourced from the player's ROM.

These are model-driven **temporal** improvements, not GPU instruction-level
RGB16/Blitter composition. In particular, the intermediate color pattern,
scanline publication, and GPU bus timing still require source-level parity
and physical-Jaguar/video corroboration.

## Regression scope

- Original Jaguar title ROM wait, object-buffer, file-layout checks: PASS.
- GCC/Clang 95-field PPM trace parity: PASS (95 identical files).
- GCC/Clang strict Release builds: PASS.
- Seven focused title/frontend tests per compiler: PASS.
- `test_title_gpu_reveal_r79` under GCC/Clang ASan+UBSan: PASS.
- Map Maker: 841/841, AMP overlay: 94/94, door flow: 42/42 per compiler: PASS.
- Retail-ROM Xvfb startup: GCC/Clang validated original ROM, resource data,
  and JagPEG textures; process intentionally stopped after eight seconds.
  No claim of full gameplay testing or capture of all GPU effects.
- Full historical suite and interactive physical Jaguar equivalence remain
  unverified.

## Licensing and distribution

This change introduces no external library. R78 source, original Jaguar
reconstruction and pre-existing Musashi/SoftFloat notices are retained.
No cartridge ROM, derived screenshots, original proprietary GPU binaries,
Atari SDK files, audio, game artwork or developer emulator files are bundled
in the *new material*. The inherited optional prototype texture pack's
separate rights/provenance warning still applies. Making source available
is not a grant of copyright rights to game content.
