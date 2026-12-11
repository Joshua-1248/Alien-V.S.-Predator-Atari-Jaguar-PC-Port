# Alien vs Predator (1994 Atari Jaguar) — PC Port Historical Addendum

**Cumulative development history: first native-port revision / M1 through R134**  
**Baseline for this document:** R134 (RE #17, 20 October 2026)  
**Purpose:** durable handoff, retrospective, technical decision log, regression history, current work, and future packaging rules.  
**Scope of certainty:** compiled from the surviving PC source-tree milestone report, archived historical notes and audit handoffs, R96–R134 release notes, original-retail-ROM investigations, and the user's gameplay reports. Details without a surviving per-revision record are clearly marked rather than invented.  
**Important:** R114 reconstructs the missing Jaguar Predator multispectrum video-format handling. R115 fixes the Predator cloak-hum looping voice lifetime without altering original cloak timing, vision modes or gameplay.

## A. Non-negotiable port requirements

1. **Original Atari Jaguar Alien vs Predator (1994) behavior is authoritative.** Preserve the original game logic of the Marine, Alien and Predator campaigns, original collision, enemy AI, door logic, weapons, pickups, interactions, audio events, animations and other retail gameplay. Original Jaguar ASM, retail ROM and correctly interpreted hardware operations outweigh host approximations; readable C is a reconstruction and must be checked when in doubt.
2. **No invented gameplay corrections.** Do not substitute new pathfinding, balance changes, arbitrary movement factors, probabilities, audio pitch multipliers, guessed waveforms, or watered-down collision to hide a port defect. The Alien Queen alone must remain confined to her original throne room; ordinary enemies must be able to use authored open passageways and elevators.
3. **No debugging/diagnostic patches in normal deliverables.** Fix source-supported faults directly. Do not alter working code or reorganize the project without approval; preserve existing control settings, cheats, saves, assets and other PC enhancements.
4. **Original retail tick is 10 Hz.** Host redraw rate / Smooth Presentation are presentation-only and may not change simulation timing, weapon cadence, collisions or AI decisions.
5. **Rights and attribution.** Bundle neither the commercial `AVP.jag` nor extracted commercial graphics/audio, private GPU/DSP images, proprietary wave ROM, save files, caches, or private Ghidra project databases. Preserve all existing credits, licenses and provenance notices. Original game assets remain owned by their rights holders.
6. **Release policy since R104:** include **current full source only**, GCC and Clang x86-64 Linux executable builds (both mode `0755`), current release notes, and **this complete updated historical addendum**. **Do not bundle ZIPs of older releases.** A source-only ZIP may also be supplied. Prefer four concurrent compiler jobs when appropriate; do not saturate all cores.
7. **R130 retains the original Jaguar gameplay rules, not a claim of 100% hardware parity.** The R126 Medkit repair is a host-audio voice lifetime correction; R122–R125/R127–R130 renderer changes are presentation-only. Differing original GPU/OP rasterization, DSP/JERRY synthesis and runtime traces still require verification. Regression PASS means only the listed coverage was exercised.

## B. Source authority and asset chain

- Source chain: preserved Atari Jaguar Motorola 68000 ASM → RE #7 readable-C reconstruction → native PC game core → Linux/Windows hosts and Jaguar GPU/Object Processor/JERRY DSP software adapters.
- Canonical 4 MiB retail `AVP.jag` SHA-256: `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`.
- The original ROM ordinary 68000 executable stream at cartridge offset `0x3804` decompresses to **99,072 bytes**, and data stream at `0xE840` decompresses to **60,248 bytes**. Both were reported byte-identical to the preserved corresponding assembly-generated images. That does not prove translated C, GPU, DSP, or PC runtime exactness.
- RE #7 ordinary-68000 source closure reported zero unresolved labels **in its scoped inventory**, with a later independent Hall-of-Fame/MJP correction. This scope explicitly excludes the Jaguar GPU, Object Processor, DSP and exact host timing.
- Historical independent comparison identified 783 PC/C function entries: 616 token-identical, 124 changed, 1 renamed+changed, 41 PC-only, and 1 original-C-only. The 167 review classes are not 167 proven gameplay bugs.
- GPU work recovered five maze overlays, resident GPU slices and JPEG quantization tables (448/448 tested coefficients); this does not establish the exact hardware screen or Object Processor timing. A previously assumed 706-byte GPU overlay was corrected to a proven 208-byte transfer at `0xF03A00`.
- FullSynth JERRY DSP image was reported as 2,952 bytes, with five unresolved data-dependent indirect branches. A historical Ghidra SLEIGH model failed to emit correct control-flow p-code for those jumps; the branch semantics and exact output remain unproven. Optional original `jagwave.rom` is never bundled.

## C. First port: chronological feature/milestone chain (M1–M5)

The following milestones are the oldest surviving *primary source-tree* status history. **Milestone designations (M1, M2, etc.) are distinct from numbered R1–R119 release numbers; there is no surviving trustworthy one-to-one conversion for every early R.**

| Milestone | Delivered or established | Boundaries / failures recorded |
|---|---|---|
| **M1 native host integration** | Linux/X11 window, 32-bit framebuffer, virtual active-low Jaguar pad, C core hooks replacing Jaguar MMIO, original 10 Hz tick, canonical retail ROM SHA-256 checks, FILES.DAT scanner, GZIP inspection, maze-cell binding, strict GCC/Clang builds. | Initial software ray and top-down renderer were diagnostic; original textures, sprites, GPU/OP, HUD, weapons and audio were not yet integrated. |
| **M1.3** | Frame presentation before first simulation tick, startup/tick logs, launcher accepts locally supplied `.jag` file. | Black-screen startup troubleshooting; these diagnostics did not constitute retail game completeness. |
| **M1.6** | Host F8 No-Clip for exploration while leaving normal retail collision in place when disabled. | Still an integration slice, not yet the complete translated `PlayAvP` loop or populated three-species gameplay. |
| **M2.1** | Resizable X11 render surface, F12 options menu keyboard/gamepad direct binding capture. | Still building retail host infrastructure. |
| **M2.4–M2.6** | Retail startup behind `debug_mode_immediate_in_game`, locally created ROM asset cache, stage/species reload via `restore_level()`, settings compatibility. | Initially AMP placement/templates not yet available; no fabricated actors. |
| **M2.5** | AAF animated world sprite infrastructure. | Original sprite format and hardware drawing semantics required later corrections. |
| **M3.0** | 10 Hz default corrected, ROM-backed Marine/Alien/Predator first-person art (FILES 133–184) and CRY16 palette binding, weapon poses driven by original MAZESCRN state. | GPU/OP and audio still not fully faithful. |
| **M3.1** | Original four-by-15-level authored AMP placement groups recovered: **60 lists, 1,020 placement records**. | Actor spawning intentionally deferred until exact AMP template definitions were recovered. |
| **M3.2** | **60 original AMP template definitions**, first-visit random population records and real authored actor/object population integrated. | More progression/audio/visual testing needed. |
| **M4.0–M4.2** | Real original campaign loop integrated; virtual Jaguar-controller mode restored as fidelity default; removed PC action-map interference in retail menus; atomic X11 framebuffer swap corrected visible flicker. ROM-backed HUD messages, ambient descriptions for all 15 levels, ambient reserved mixer voice, original MJP frontend flow. | Normal frontend/hardware domains still subject to GPU/DSP fidelity gaps. |
| **M4.4** | Source-backed sprite scale/transparency, original HUD/font, Jaguar button bindings, Smartgun/PlacedEf sound-handle fixes, character selection and full-scene Smooth Presentation corrections. | Improvements, not full original hardware emulation or pixel parity. |
| **M5.0 static-recomp side track** | Original `MAIN/ROM.S` retail boot module translated for native execution over modeled big-endian Jaguar memory/MMIO, transfers toward original `$8000` RAM entry. | **Separate experimental track:** a tiny original bootstrap, not all CPU routines and not a replacement for the working reconstructed-C game. |

## D. Revision coverage rules

This record includes the **full numeric R1–R115 span** below. Where a primary note or source comparison is available, the entry names the evidence and documented change. Where only milestone-level or later retrospective evidence remains, the entry explicitly says **individual changelog unavailable**; the underlying stage history is retained in Section C. Do not take undocumented revisions as proof that features first appeared in any precise R number. Older ZIPs are **not** embedded in current releases.

### Complete R-series chronology (every revision number represented)

| Revision | Recoverable change or evidence status |
|---|---|
| **R001** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R002** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R003** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R004** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R005** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R006** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R007** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R008** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R009** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R010** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R011** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R012** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R013** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R014** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R015** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R016** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R017** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R018** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R019** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R020** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R021** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R022** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R023** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R024** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R025** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R026** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R027** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R028** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R029** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R030** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R031** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R032** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R033** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R034** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R035** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R036** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R037** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R038** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R039** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R040** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R041** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R042** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R043** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R044** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R045** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R046** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R047** | Individual R-series changelog unavailable in recovered materials. The first-port M1–M5 progression is documented in Section C; do not assign its features to this exact R without more evidence. |
| **R048** | Recovered later for doorway/source comparison; `SafePos()` collision source subsequently shown identical to R57. Earlier feature-by-feature changelog unavailable. |
| **R049** | None |
| **R050** | None |
| **R051** | None |
| **R052** | None |
| **R053** | None |
| **R054** | None |
| **R055** | None |
| **R056** | None |
| **R057** | Historical collision/AI baseline: `SafePos()` source matched R48; precedes added PC door-align helper. |
| **R058** | Added PC-only `amp_align_open_door` after blocked AMP movement, plus `avp_collision_open_door_ahead`; did **not** cover bare unpaneled archways. Not original Jaguar navigation. |
| **R059** | Added checks for inactive/stale collision-grid AMP owners, preserving 0xFFFF placement exclusions; review as host lifecycle protection. |
| **R060** | Base for documented R61 projectile / enemy Marine ranged-attack fixes. Separate change log not recovered. |
| **R061** | Removed persistent zero-vector disc/fire/bolt projectiles using original impact/release path; fixed emulated TOM raster-beam parity and enemy Marine flamethrower branch reachability; verified test failures on R60, pass R61. Beam remains host approximation. |
| **R062** | Individual R-series changelog unavailable; R61 and later RE14 R68 baseline bound this historical interval. |
| **R063** | Individual R-series changelog unavailable; R61 and later RE14 R68 baseline bound this historical interval. |
| **R064** | Individual R-series changelog unavailable; R61 and later RE14 R68 baseline bound this historical interval. |
| **R065** | Individual R-series changelog unavailable; R61 and later RE14 R68 baseline bound this historical interval. |
| **R066** | Individual R-series changelog unavailable; R61 and later RE14 R68 baseline bound this historical interval. |
| **R067** | Individual R-series changelog unavailable; R61 and later RE14 R68 baseline bound this historical interval. |
| **R068** | Documented working game/source fidelity baseline for RE14; had AMP/collision lifecycle changes, quicksave safety, native input/Predator cloak changes, first-person weapons, honor/collectable fixes. Per-R68 complete notes not recovered. |
| **R069** | Preserved gameplay baseline for independent whole-source audit: 244 original files intact, GCC/Clang builds, 45/45 bounded actor/grid sweeps and 3/3 cross-process saves in historical runner. These are not complete campaigns or Jaguar pixel parity. |
| **R070** | Source-preservation and review continuation; precise R70 gameplay delta not established in available records. |
| **R071** | Game-source baseline for later frontend presentation repair; individual R71 changelog not recovered. |
| **R072** | Frontend framebuffer selection correction for missing game-over/endgame screens that previously needed minimize/maximize; later R73 preserved this. Source-specific release note not recovered. |
| **R073** | Retail FILES title art (208 background, 205 ALIEN, 207 PREDATOR), staged reveal, original character briefing and endings presentation. Source notes admit host-derived timing/placement rather than hardware-certain OP choreography. |
| **R074** | Terminal input release deadlock: synchronous COMPUTER A/B release polling now refreshes host keyboard/gamepad while active; Escape maps to original C/Back during computer use. Did not change original COMPUTER.S logic. |
| **R075** | Consolidated correct original PC terminal readpad refresh and held-button-release behavior; documented retail title and terminal input limitations. |
| **R076** | Original ROM RDB terminal menu records and exact text coordinates for main/security, medical and escape capsule menus; verified original Computer A/B/C paging state test. |
| **R077** | Title zero-color transparency changed from a made-up near-black RGB threshold to Jaguar OP RGB16 logical color-zero semantics; preserves nonzero dark logo detail. |
| **R078** | Source baseline for R79 UI reorganization; no independently recovered per-R78 changes. |
| **R079** | Reorganized F12 to Controls, Cheats, Miscellaneous; Gamepad/Joystick, Key Bindings, Mouse; independent horizontal-only mouse look, sensitivity/acceleration, button capture, No-Clip; original 10 Hz retained. |
| **R080** | Title background partial-reveal uses Jaguar packed RGB16 fractional arithmetic in place of RGB24 multiplication; title timing still approximate. |
| **R081** | AAF47 bullet impact nearest-neighbor pixel sampling for minification; targeted overlap fix only, did not yet correct malformed empty AAF columns. |
| **R082** | Original enemy recoil semantics: removed extra PC `oldenergy=energy` assignment, preserving original eight-step old-energy snapshot timing; Queen, AI and native enhancements unchanged. |
| **R083** | Original DoEffect retail sound voice arbitration corrected to remove unoriginal third-pass same-sound replacement when using original 98-entry descriptors; --help documents --wave-rom; GCC/Clang tests. |
| **R084** | Original SFX/DoEffect parity baseline preceding R85. Detailed R84 release note not recovered. |
| **R085** | F12 Audio: Player Pain Sounds On/Off (default On), affecting only player pain vocalizations, RNG and visuals unchanged; original Ghidra player pain and DSP jump research. |
| **R086** | RE15 Jaguar Ghidra CPU/GPU/DSP research phase. No reliable R86 gameplay change record located. |
| **R087** | RE15 Ghidra/dataflow continuation (separate audit record). No reliable R87 gameplay change record located. |
| **R088** | RE15 Jaguar Ghidra/DSP analysis period. No reliable per-release gameplay change record located. |
| **R089** | RE15 JERRY FullSynth multiplier/modulo/Ghidra register dataflow analysis. Not proof of exact DSP waveform behavior. |
| **R090** | RE15 fidelity research interval. No reliable per-release gameplay change record located. |
| **R091** | RE15 fidelity research interval. No reliable per-release gameplay change record located. |
| **R092** | RE15 fidelity research interval. No reliable per-release gameplay change record located. |
| **R093** | RE15 Ghidra analysis package/handoff preceding R94. No demonstrated full GPU/DSP implementation. |
| **R094** | Port restoration: campaign start/reload MazeList/fade, non-solid revisited dead egg/cocoon, title score backward music loop, self-destruct countdown message progression. Two Linux compilers passed; title laugh/pitch/door fidelity still open. |
| **R095** | Complete playable predecessor to R96; R95 pursuit still incorrectly counted floor-valid 0xFFFF placement exclusions as solid AMP occupants. Exact full R95 delta otherwise not independently documented. |
| **R096** | Open door/archway/elevator chase fix: stop treating walkable floor-valid 0xFFFF placement exclusion as live actor occupancy in chase. Original SafePos closed-door geometry retained. Later R97 found random-spawn regression. |
| **R097** | Restored 0xFFFF random spawn exclusions; guarded PC-only open-door recovery from committing invalid SafePos moves; reclaimed completed sound voices even after loop handles clear, fixing user-reported missing effects until pause/options sound workaround. User confirmed gameplay/audio working again. |
| **R098** | Marine tracker +14 display coordinate correction and tiny-font 4px numeral cells; Smartgun yellow/orange flash vs smoke palette assignments corrected; weapon switch first-frame fully-equipped visual glitch corrected. |
| **R099** | Original ROM-backed medical/security/arsenal/species/escape/self-destruct terminal text, menu prompts, A/B/C paging and coordinates expanded; original font resources. Color/timing parity remained open. |
| **R100** | Routed cartridge terminal strings through original FONT.S `pr_string` typewriter (3 VBlank cadence, typing SFX, cursor, controls); removed premature PC English placeholders. |
| **R101** | Used original computer CLUT palette entries 252..255 for 2-bpp text/lines; corrected ROM-authored `>` selector x=35, y=80 + 20 rows. Exact hardware CTEXT INDEX still unverified. |
| **R102** | Narrowed terminal cursor erase from oversized rectangle to original glyph bounds; protected surrounding CTEXT pixels; test fails on R101, passes R102. |
| **R103** | Cleared stale remembered terminal cursor when text layer transitions to new screen; prevented erasure of new screen at prior cursor location; tests passed. |
| **R104** | First current-only GCC/Clang distribution packaging with 0755 executables/no older ZIPs; tried shared AAF minified sprite nearest filtering, tracker compass counter-rotation/number draw, pause cursor OP +14 alignment. User later showed sprite artifacts and incomplete HUD remained. |
| **R105** | Extended destination-center sampling to magnified effects, recovered Predator bottom-left HUD oscillograph art and audio-driven retained rows, corrected early decloak invisibility-flag clear; original five vision states retained. Sprite bug still present; full regression suite not certified in original R105 note. |
| **R106** | **Real blue-bar root cause:** AAF frame zero-offset columns were read as CRY16 pixels from frame header/table (AAF47/39 etc.). Shared decoder rejects zero/in-table offsets; also built an indexed Marine tracker before one RMW compositor pass. That tracker initially double-applied +14 Y to its brushes. |
| **R107** | Fixed tracker indexed upper (16,111), lower (16,175) and edge (112,198) brushes at HUD-local Y; +14 applied only during final display; corrected meter digits positioning. User said almost perfect but overlap differed from Jaguar reference. |
| **R108** | First attempt to hide underlying Marine security-panel divider x=78..79 while scanner visible. User proved visible bright line remained because mask compared screen Y with local Y. |
| **R109** | Corrected divider suppression Y to screen y=125..211 (preserve y=212..213 border), with regression failing on R108/passing R109. User found additional double opacity at tracker rim/housing. |
| **R110** | Replacing rather than double-blending base Marine HUD art beneath full separate tracker footprints (x=16..111/y=111..199 and x=112..127/y=198..199); fixed 436-overlap-pixel double-brightening. Still subject to live original-hardware comparison. |
| **R111** | Digital PC-gamepad stick threshold matches Jaguar 0.65 gate, optional analog reaches full strength at 90% stick travel; original species speed, 10 Hz tick, player physics, keyboard full-strength input unchanged. GCC/Clang builds, regressions and ROM startup passed. |
| **R112** | Seven Alien/Predator weapon command streams audited against the preserved C reconstruction and retail ROM sound descriptors; new species weapon-cycle regression. PC action mode makes Alien Jaguar-C tail attack accessible by default on keyboard C and gamepad Jaguar-C button and retains compatibility with legacy R111 settings lacking bindings. Gameplay weapons, damage, projectile movement, 10-Hz timing, collision, and enemy pain states unchanged. GCC/Clang Release and tests documented in release notes. |
| **R113** | Alien bite/claw launch-sound mapping swapped per live report, hit-conditional Alien/Predator melee contact sounds added, Smart Disc contact event/PCM investigated but live audibility still open, GCC/Clang full suites pass. |
| **R114** | Source-proven missing Predator vision VMODE reconstructed from full five-entry RDB.DTA (VMODE,X_FADE) table; original Jaguar RGB16/RGB24 line-buffer interpretation in PC presentation; cloak state, control/timing and gameplay unchanged. |
| **R115** | Predator cloak-hum (`VSX20`) playback lifecycle corrected: retain real TFX handle, release old sustained loop on vision change, release without replay on decloak; preserve all five vision modes and original state timing. |

## E. Established behavior and systems to preserve

**Original campaigns and progression.** Marine, Alien and Predator playable campaigns; 15 original authored levels; species character selection, save/restore, doors/elevators, air ducts/vents, interactive computers, logs, medical/arsenal/escape pod, self-destruct, motion tracker/automap, combat/pickups, enemies, Queen, alternate endings, credits, original HUD and character-specific equipment. The user previously reported completing Marine normally, Alien with cheats and Predator; this confirms practical playability on their Linux Mint system, not fully automated hardware-level parity.

**Renderer.** Software PC recreation of Jaguar maze/panel rendering using original JagPEG textures, AAF sprites, CRY16/RGB conversions, original GPU resource metadata, Object Processor sprites and HUD CRY read-modify-write blending. Includes distance fog, original sprite/muzzle palettes, title/briefing screens, terminal font streams, weapon model/overlay timing, Smartgun flash, interpolation while preserving 10 Hz original simulation. Differences still possible at the per-pixel/phase/object-level.

**Audio.** Original effect and score descriptor selection, ambient looping, music, PC FullSynth/JERRY adaptation, six general effects voices, original speech/pain effects, motion tracker beeps. A loop-handle/voice-reclamation defect made effects disappear until entering pause; fixed R97. Original JERRY waveform/pitch/noise, stereo and precise voice envelope behavior are **not** certified sample-identical.

**Controls/host.** Full original Jaguar D-pad/A/B/C/Pause/Option/keypad mappings in Jaguar fidelity mode; PC keyboard/gamepad, F12 bindings/options/cheats, optional horizontal-only mouse look, rebindable buttons, PC-only No-Clip, optional analog movement, full-size and resizable X11 image, both GCC/Clang builds, Linux Mint graphical double-click. Save files and per-executable `settings.cfg` remain user-owned and excluded from packages.

**Persistence.** Original EEPROM-style save semantics adapted for host, independent PC quicksave/quickload, replayable stage/world state; historical tests 3/3 cross-process species saves. Do not treat this as proof of every special-case save/restore, endgame and transition branch.

## F. Lessons learned: failed approaches and how they were superseded

| Earlier attempt, mistake or unreliable claim | Evidence / correction | Preserve going forward |
|---|---|---|
| Early M1 diagnostic maps/renderer were treated as close to original game | M1 status explicitly says no retail sprites/OP/audio/game loop yet. | Maintain original gameplay C and actual retail ROM resources; don't call early milestones completed port. |
| Collision/archway complaint blamed on R58 door realignment alone | R58 only works for door flags; ordinary archways have no such trigger. | Investigate original AMP/grid occupancy, SafePos, physical doorway width and per-map conditions; Queen confined only in her original special case. |
| `0xFFFF` excluded floor cells counted as active occupants | R96 removed false collision during **chase**; R97 restored spawn restrictions when shared predicate inadvertently leaked to random placement. | Keep placement and pursuit predicates separate. |
| Door alignment committed a retreat position rejected by SafePos | R97 guarded an already-safe actor; retained bounded recovery for an actor already overlapping inflated boundary. | Do not bypass geometry; preserve original blocked-door semantics. |
| Sound effects were dropped, pause→Options→scroll→unpause temporarily restored playback | R97 identified completed DSP voices whose CPU loop handles had been cleared, preventing voice reclamation. | Keep proper loop tail/end cleanup without changing original sound priority/stealing rules. |
| Individual source texel rectangles caused spark artifact; R81 nearest sampling claimed enough | R104/R105 broadened sampling but blue vertical bars persisted in actual gameplay. | R106 source-proven **AAF zero-column offset** fix is the primary root cause. Don't reintroduce pointer-zero read into frame headers. |
| Separate sprite scaling/opacity assumptions caused wrong flash color | R98 mapped original yellow/orange Smartgun flash palette to flash asset and gray smoke palette to smoke. | Use original resource/palette cross-references. |
| Extra frame of fully equipped weapon during equip transition | R98 corrected presentation initial pose while retaining original weapon-switch timing. | Keep original CPU weapon state machine. |
| Terminal host-authored English and instant typed text | R76/R99 ROM-backed records, R100 original FONT.S typewriter. | Use exact source text, coords and correct typing timeline. |
| Terminal cursor color/placement/erasure approximated | R101 recovered palette/position; R102 glyph-sized erase; R103 stale cursor invalidate. | Validate CTEXT OP INDEX and original screen transitions before claiming complete parity. |
| Tracker drawn directly into the world more than once | R106 indexed scratch + one RMW pass. | Construct exactly one complete indexed scanner and blend once. |
| R106 indexed scratch applied Y offset twice | R107 restored HUD-local brush coordinates and final +14 only. | Keep all tracker resource coordinates local until final OP display. |
| R108/R109 only masked two divider columns | User still saw brighter overlapping lower-left contours. | R110 suppresses base HUD art for **entire original tracker footprint** while tracker is visible, preserving normal HUD when absent. |
| Predator oscilloscope looked static | R105 retained waveform rows and audio-based updates at HUD event cadence. | Confirm exact HP2 blitter sampling and scroll on original Jaguar before claiming 1:1. |
| Cloak flag cleared before authored decloak animation ended | R105 removed early PC-only invisibility-flag clear. | Keep original Predator cloak state machine/fades, not guessed delays. |
| R110 pad considered any nonzero stick value a digital direction | R111 uses 0.65 digital gate and optional analog full-strength at 0.90 physical deflection. | If user still sees keyboard-only slow run, investigate actual tick/physics/collision state, not arbitrary movement speed. |
| A combined test invocation times out or GCC/Clang suites collide on shared filenames | Historically tested suites sequentially / resumed; do not mark interrupted run PASS. | Distinguish test-runner execution issue from game regression; avoid test-only diagnostic patches in deliverables. |

## G. State as of R112 (historical): working, candidate, unverified

| Subsystem | Current engineering status | What is NOT yet proven |
|---|---|---|
| All 3 campaigns, 15 maps, populations | Integrated; user has completed all three on Linux, Alien with cheats | Each objective/ending/save branch frame-perfect vs Jaguar. |
| Enemy collisions/doorways/lifts | User confirmed R97 worked again after R96/R97 changes; tests cover open/closed real map cases | Every original level passage, nonstraight AI routes and Queen special-case parity. |
| Gameplay SFX availability | R97 user-confirmed audible restoration | Sample-perfect JERRY output and all sound priority/loop cases. |
| Original terminals | R99–R103 ROM-backed text, cursor, typewriter and palette changes | Exact OP INDEX, all terminal transition colors/frames, self-destruct audio pitch. |
| Marine motion tracker | R106–R110 indexed construction, Jaguar source artwork, fixed HUD-local coords, full-footprint overlap | Exact original Jaguar pixel equality / phase / changing compass/ring values during full gameplay. |
| Impact/napalm/puff sprite artifacts | R106 zero-offset AAF decoder fix grounded in cartridge data | Exhaustive every AAF frame and magnification/occlusion pixel match. |
| Predator HUD oscilloscope/cloak/vision | R105 oscillator/decloak parity changes; original five vision state path retained | Full HP2 waveform phase, vision color/culling, cloak visibility on original GPU and complete audio effects. |
| Alien and Predator weapons | R112 audits all three Alien attacks and four Predator weapons, real attack-cycle regression, ROM-backed sound IDs, and PC Alien-tail binding; existing gameplay scripts are preserved | Full 1:1 verification of synthesizer output, visual animation timing and gameplay on real Jaguar hardware is still open. |
| Movement | R111 host gamepad digital/analog correction; original species speed constants remain | User's exact under-speed feeling on particular hardware; keyboard-only case not explained by pad patch. |
| Jaguar GPU/OP | Real artwork/textures and multiple source-proven corrections | Pixel/timing-accurate GPU overlays, all transparency, CLUT fields, sprite ordering, title movement. |
| JERRY DSP/audio | Functional PCM playback, R97 voice recycling, original descriptor table/DoEffect logic | Authentic JERRY wave ROM and exact sample frequencies, modulation, noise, stereo, release envelope, Predator laugh. |
| Windows | Source contains Windows host implementation | Native Windows compilation and actual gameplay not verified in recent Linux checks. |

## H. Original-referenced tracker coordinates (do not reintroduce old errors)

- Base Marine HUD: original FILES resource 185, indexed **320×200**, displayed at native screen Y **+14**.
- Tracker upper resource 192: **96×64** placed at HUD-local **(16,111)** covering y 111–174.
- Tracker lower resource 193: **96×25** placed at HUD-local **(16,175)** covering y 175–199.
- Right-hand edge resource 196: **16×2** at HUD-local **(112,198)**.
- Ring resource 191: eight **128×60 1-bpp** frames, at local (24,115), clipped/scaled according to retail brush semantics; contact BLIPS resource 195 uses eight 8×7 1-bpp cells; MTRAKILL resource 194 is only 800 bytes and must **not** be treated as a guessed 96×89 8-bpp brush.
- Tracker center local **(64,154)**; main digits local **(48,184)**, two 8×9 original Marine score font glyphs; tiny hundredths local **(70,188)**, two 4×5 glyph cells from OVERS.DB. Background/foreground source indices `$EB/$E3` (subject to original CRY/RMW semantics).
- The extra vertical 14 pixels belong **only** when compositing the final HUD bitmap onto the displayed 320×228 native framebuffer.
- The base Marine HUD has real art beneath the tracker. When the tracker is enabled, its original footprint replaces that underlying base picture, with original main HUD outside the footprint preserved. When disabled, all original base HUD pixels remain visible.
- Historic reference: the user's Jaguar screenshot with the door and Pulse Rifle has an independent-looking scanner whose radial lines terminate at the circular housing and whose lower meter is visually separate. The PC should match this reference and original ROM, not invent a new radar aesthetic.

## I. Alien / Predator next-work backlog (after Marine tracker sign-off)

**Alien:** original claw, bite, tail attack sequencing, attack hit/window/range, animation integration, pain/death/idle cues, source sound IDs and sound-event timing; verify enemy-vs-player hit branch rules, facehugger/cocoon interactions and campaign end conditions. Do not interpret the existing art and attack dispatch alone as proof all original weapons are finished.

**Predator:** original wrist blades, Smart Disc throw/flight/return/catch, shoulder cannon/energy/projectiles, remaining weapons and honor availability, medkit and health regeneration, cloak transitions/energy conditions and cloaked visibility, all vision modes and cycling, the oscilloscope/waveform and all related FX/cues. Preserve the existing original JERRY source allocations and exact event order; investigate incomplete / missing effects through playback lifetimes, not invented sounds.

**Shared sound:** compare `PLAYER.S`, `WEAPONS.S`, `MAZESCRN.S`, `AMP.S`, `MUSIC.S`, original `DoEffect` and DSP FullSynth with ROM-backed output. Make sure loops terminate, voices are reclaimed, title Predator laugh plays, self-destruct alarm frequency/shape matches original **only when independently verified**. A PC host sound or optional reconstruction is not automatically an accurate Jaguar DSP sample.

## J. Verification policy and current release checks

- Rebuild complete source in strict Release **independently** with GCC and Clang; run complete C/C++ regression tests sequentially to avoid shared temporary executable collisions.
- Original ROM startup smoke confirms only that the executable validates the cartridge, decodes known resource classes and reaches an expected screen; it does **not** confirm full gameplay or authentic hardware colors, movement, weapon effects or audio.
- Add a directly source-backed regression to prevent a confirmed defect, not an instrumented user test build. Historical regressions for R97 loop voices, R96 chase vs R97 spawning, R106 AAF missing columns, R107 HUD Y, and R110 overlap are especially important.
- Preserve no-regression baselines on source/body level and user-confirmed behavior. A new revision is a **candidate** until gameplay verifies the specific previously reported issue.
- R111 reported: GCC and Clang strict Release PASS, both full suites PASS, movement routing tests PASS, retail ROM auto-startup PASS, full and source ZIP integrity PASS, GNU/Linux binary mode `0755` PASS. These are preserved **historical reports**, not rerun by merely adding this addendum.
- Do not claim complete Jaguar-versus-PC image/audio parity without synchronized authentic Jaguar captures and relevant source/hardware investigation.

## K. Packaging, installation and compilation — continuing requirements

**Every new full ZIP must contain:**

```
RELEASE_R###/
  R###_RELEASE_NOTES.md
  AVP_PC_PORT_PROJECT_ADDENDUM_R001_TO_R###.md
  SOURCE_R###/                        # current complete source, licences, notices
    docs/AVP_PC_PORT_PROJECT_ADDENDUM_R001_TO_R###.md
  linux_x86_64/gcc/avp_pc             # Linux ELF, 0755
  linux_x86_64/clang/avp_pc           # Linux ELF, 0755
```

If a source-only ZIP is also published, include this addendum inside its source `docs/` and, optionally, at the ZIP's root. Do **not** insert rollback archives, earlier release ZIPs or copyrighted original cartridge data into current releases. Existing `LICENSE.md`, `PROVENANCE.md`, `CREDITS.md` and `THIRD_PARTY_NOTICES.md` must remain inside current source.

**Linux Mint:** extract using Nemo/Archive Manager or `unzip` to a normal executable filesystem; place legally owned verified `AVP.jag` next to either compiled `avp_pc`, select that binary, and double-click. The Unix executable bit is already 0755; if the file manager offers a choice, select **Run**. The actual checkbox lives in Nemo → Properties → Permissions → **Allow executing file as program**. The ZIP cannot override a `noexec` mount or a local file manager's security behavior. A `.desktop` script is not necessary to run the bundled ELF.

**Independent source builds:**

```bash
cd SOURCE_R###
cmake -S . -B build-gcc -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DAVP_STRICT=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-gcc -j4
CC=gcc CXX=g++ bash tests/run_tests.sh
cmake -S . -B build-clang -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DAVP_STRICT=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-clang -j4
CC=clang CXX=clang++ bash tests/run_tests.sh
```

The user may continue using GCC as the daily binary and Clang as a cross-compiler fallback. Neither is inherently more Jaguar-accurate; code correctness demands matching behavior under both. Maintain executable permissions and confirm them after **Linux-native ZIP extraction**, since some generic ZIP libraries strip POSIX mode information.

## L. Evidence index, limitations and handoff protocol

Surviving sources used to compile this addendum (when a note exists, it is preferable to any remembered assertion):

- `SOURCE_R111/PC_PORT_STATUS.md` — M1–M5 project milestones and first host/core integration.
- `SOURCE_R111/STATUS.md`, `docs/RE7_*`, `docs/TRANSLATION_MATRIX.md` — RE #7 ordinary-68000 core closure scope and remaining GPU/DSP limits.
- Historical independent `RE14_WHOLE_CODE_STATUS.md`, `RE14_GAMEPLAY_SOURCE_FIDELITY_PHASE1.md`, `RE15_RE14_RECOVERY_HANDOFF.md`, `RE15_FULL_PORT_SWEEP_REPORT.md` — R68/R69/R82 handoffs and fidelity caveats.
- `RE15_DOORWAY_ARCHWAY_SOURCE_AUDIT.md` — R48/R57/R58/R59 source and original-map collision investigation.
- `RE21_R61_NOTES.md`, `RE21_R73_NOTES.md`, `RE21_R74_NOTES.md`, `RE21_R75_PC_TERMINAL_INPUT_NOTES.md`, `RE21_R76_PC_RETAIL_TERMINAL_MENUS.md`, `RE21_R77_TITLE_OP_TRANSPARENCY.md`, `RE21_R79_CONTROLS_MOUSE_F12.md`, `RE21_R80_TITLE_RGB16_FADE.md`, `RE21_R81_IMPACT_SPARK_SAMPLING.md`, `RE21_R82_ORIGINAL_RECOIL_PARITY.md`, `RE15_R83_RELEASE_NOTES.md`, `RE15_R85_NOTES.md`, `RE15_R94_RELEASE_NOTES.md`.
- R96–R112 current-session source/release notes, regression definitions and user-provided live screenshots/audio experiences. This newly bundled source retains some of the original notes (e.g. R61, R83, R101, R102, R104 and R105), but **does not re-embed every earlier historical report**; they remain independently retrievable history.

**Known archival gap:** standalone per-number R1–R47 and some R49–R95 changesets were not recovered from the accessible evidence set. Their existence is covered by the R-number ledger, but their individual internal changes cannot be responsibly reconstructed from later compiled state. To complete a true per-file forensic changelog, retrieve the specific historical source archives/patches and compare content/hashes against the immediate predecessor. Do not extrapolate unproved details or claim zero undiscovered bugs.

**Handoff for every next revision:** (1) recover latest code plus this cumulative addendum, (2) inspect original Jaguar ASM/ROM and user screenshots, (3) describe source-proven hypothesis, (4) apply minimal correction without changing unrelated gameplay, (5) compile GCC+Clang and run full regressions, (6) perform relevant original-ROM test, (7) record *what is actually verified* and what remains unverified, (8) update the cumulative addendum to the new version, (9) release clean source/GCC/Clang/notes/addendum only.

**Historical R112 task order:** R112 audits the original Alien/Predator weapon scripts and ROM sound descriptors, corrects the missing Alien third-attack PC binding, and adds seven-weapon attack-cycle regression. Original-gameplay fidelity beyond this coverage is not yet certified. **Next requested focus: enemy pain-state logic**, specifically the user-reported discrepancy in which NPCs recoil on every damaging hit; first establish original Jaguar damage/reaction gates from ASM/ROM, then change only the confirmed reconstruction mismatch. Preserve R97–R112 audio, movement, sprite and HUD corrections.

---

*Original Atari Jaguar game and commercial assets belong to their respective rights holders. This addendum is a historical/technical record of the PC reverse-engineering effort; it does not transfer or waive their rights.*


## M. R112 Alien/Predator weapon evidence and remaining tasks

- Source: `src/game/mazescrn.c` weapon definitions (`alien_defs`, `pred_defs`), bytecode-like action arrays and `update_wep` interpreter; `src/game/amp.c` projectile handlers; `src/game/player.c` Jaguar A/B/C input and shot tracing; `src/game/weapons.c` Predator honour unlocks. Full damage values and command streams remain as found in the preserved readable C reconstruction.
- Retail ROM: canonical `AVP.jag`, original gzip RDB.DTA stream at ROM offset `0xE840`, decompressed length 60,248 bytes, RAM base `$20300`. Alien/Predator sound descriptors verified at `$20E58` (SWIPE), `$21808` (WHOOS), `$20EA8` (TAIL), `$214E8` (MELEE), `$21BC8` (ROCKE), `$213A8` (DISK1), `$21858` (WRBLA). Each is a FullSynth type-32 one-shot; original priority words were preserved without inventing replacement effects. This establishes asset presence and sound-ID correctness, not sample-accurate playback parity.
- PC-action mode previously had no default binding for Alien Jaguar-C `FIRE_C` (tail); R112 supplies keyboard `C` and gamepad physical Jaguar-C button (default index 2), with fallback for existing saved settings where this binding was unassigned. Jaguar virtual-pad mode remains untouched and PC key bindings remain customizable.
- `tests/test_species_weapon_cycles.c` now exercises all seven original attack scripts through the real weapon interpreter: Alien swipe/bite/tail, Predator combi-stick/shoulder cannon/Smart Disc/wrist blades. Confirms expected damage callback or launched projectile kind and associated ROM descriptor, with existing recharge/timing instructions unmodified. This is not a substitute for a full gameplay session.
- Enemy reaction/pain code remains **deliberately unchanged**. User-reported NPC pain on every hit needs original Jaguar conditional/probabilistic logic reconstructed with source/ROM proof rather than a guessed probability.


## N. R113: Alien first-person sound assignments and impact playback investigation

- **User report following R112:** The Alien player’s bite and claw/swipe launch sounds were reversed, and successful Alien/Predator melee and Smart Disc contacts did not produce the expected audible reaction. This exposed a major weakness in R112's seven-weapon regression, which verified only attack-start effects and did not cover contact events or mixer output.
- **R113 Alien sound mapping:** Claw/swipe now requests Jaguar retail `FX_WHOOS` at `$21808`, and bite requests `FX_SWIPE` at `$20E58`, matching the user's observed correct association. Tail remains `FX_TAIL`. No commercial wave samples are altered or embedded.
- **R113 melee contact:** The first-person `process_shot` path applied actual damage and hit flags but previously lacked any hit-conditional contact-SFX event. R113 requests one event only on a confirmed melee target. Source-backed analogue contact identities are taken from the original AMP.S enemy-damage event tables: Alien tail `NALN2`, swipe `CLAW2`, bite `NALN1`; Predator combi-stick `MELEE`, wrist blades `CLAW2`. These are separate from the swing/launch cues. No new hit chance or extra damage or pain reaction has been introduced. **Player-specific contact clip parity is not yet independently source-proven.**
- **Smart Disc investigation:** `discmove` in R112 already emitted `QHIT` on actor contact and `DSK1A` on world collision, separate from the `DISK1` throw sound. R113 exercises both actual projectile collision paths in a regression; both call the sound bridge and terminate the impact. The recovered verified Jaguar RDB.DTA module metadata shows `DISK1` priority `0x4000`, `QHIT` `0x2A00`, `DSK1A` `0x1800`, and all are non-looping. PCM rendering against the actual retail ROM is nonzero for both hit modules, but considerably quieter than the throw sound. **A real gameplay audio capture is still required** to isolate the user's missing/disguised contact noise; no artificial priority boost or second overlapping disc cue was invented.
- **Regression coverage:** `test_species_weapon_cycles` asserts the bite/claw swap, 5 melee successful-impact identities and a silent miss. `test_amp_projectile` verifies Smart Disc actor/world impact sound events. Earlier original collision and audio voice-reclamation regressions remain intact.
- **Working-baseline safeguard:** R97 enemy doorway/spawning/audio reclamation, R98 visuals, R99–R103 terminal work, R106 sprite AAF column fix, R107–R110 motion tracker, R105 Predator scope and cloak, R111 movement input correction, and R112 Alien tail binding remain unchanged. No original enemy pain-state or probability edits were made.
- **Release contract:** Full cumulative addendum from project first release, current source and GCC+Clang executables, permission `0755`, current notes; never bundle older release ZIPs, ROM or unlicensed audio.

**Next work:** isolate and address remaining *in-game* Smart Disc sound observability if the user still reports no contact sound; then compare enemy pain/reaction conditions directly against original Jaguar ASM/ROM. R112/R113 audio passing a unit test does not imply observed hardware equivalence.

**R113 final build status:** strict GCC Release PASS, strict Clang Release PASS; sequential full regression suites PASS with both compilers. Retail-ROM startup passed under both Linux builds. Original on-hardware contact sound equivalence and reported live Smart Disc audibility remain unverified.


## O. R114 Predator multispectrum: recovered Jaguar TOM video-mode records

- **User request:** while cloaked, the Predator's vision settings must produce the original five Jaguar display modes, rather than host-side guesses.
- **Original cartridge authority:** the exact retail 60,248-byte uncompressed `RDB.DTA` data stream, at relative offset `$44C8..$44DB`, contains five four-byte entries (big-endian words): `{ $06C7,$9558 }`, `{ $0EC3,$0CF8 }`, `{ $0EC3,$8880 }`, `{ $06C7,$26F8 }`, `{ $06C7,$8880 }`. Earlier PC versions loaded only the **second** word (`xtra_c`) and ignored the first (`VMODE`). Thus two of the five masks incorrectly appeared to have identical neutral output.
- **TOM register semantics:** `VMODE & 6 == 6` is 16-bit RGB (5 red, 5 blue, 6 green). `VMODE & 6 == 2` is 24-bit RGB, consuming two consecutive 16-bit line-buffer words (the first supplies GREEN and RED bytes; the second supplies BLUE byte). `$06C7` uses four video-clock cycles per pixel; `$0EC3` uses eight, compensating for the two-word RGB24 pixels. These rules follow the documented Atari Jaguar TOM video generator and the MAME/Virtual Jaguar interpretations; they are not arbitrary stylistic filters.
- **Implementation:** `src/game/player.c` retains the full two-word cartridge table, assigns both `xtra_c` and `pred_vision_vmode` at the existing original state-machine step, and restores ordinary CRY16 output on completed decloak. `src/jaguar/hw/cry.c` decodes the original RGB16/RGB24 formats. `src/jaguar/avp_gpu/software_renderer.c` emulates final TOM output using the current host's RGB-to-CRY `QCONV` compatibility bridge, using native 320-word screen resolution before optional host upscaling. Existing fade, gameplay visibility, shots, energy and sound are unchanged.
- **Tests:** `test_pred_cloak` now verifies all five full table entries under repeated keypad-6 transitions and the unchanged decloak behavior; `test_jaguar_compat` verifies hardware conversion formulas; `test_pred_vision_output` verifies screen-word pairing, RGB16 output and no effect for uncloaked or other species. No synthetic vision palettes or new thermal enemy-highlighting rules were added.
- **Limits:** the current PC world renderer produces XRGB8888 and quantizes through the original QCONV table at the output boundary; this is a meaningful hardware-compatible conversion, but not a proof of pixel-for-pixel equivalence to a fully native CRY16 line-buffer renderer. Full-screen captures against an original Jaguar (or cycle-accurate implementation) across all five modes are still needed. Test-suite success confirms covered code paths only; no on-hardware video parity is claimed.
- **Preservation:** preserve R97 voice reclamation and enemy traversal; R98–R110 HUD, sprite and terminal corrections; R111 input fix; R112–R113 weapons and contact cues; current save/configuration behavior. Remaining user-reported Smart Disc impact audibility and original enemy pain/reaction gating are separate pending work.

**Next handoff:** verify all five original Predator output modes in a live Predator campaign. Then investigate the requested original enemy pain/reaction gate without guessing a stun probability, and the remaining Smart Disc in-game contact audibility issue. Continue source+GCC+Clang+notes+addendum release-only policy with executable mode `0755` and no bundled older versions or ROM assets.


## P. R115: Predator cloak ambience must stop on decloak

- **Observed symptom:** Predator's cloaked sound continued looping when the player was no longer cloaked.
- **Cartridge evidence:** Canonical retail `RDB.DTA`, FullSynth descriptor at `$21C18` (`VSX20`), type 32/control `$80003000`, looping bit set, original priority `$3000`. This cue cannot safely be fire-and-forget.
- **R114 defect:** `do_predo` invoked the callback but stored a fake `predo_ID=1`, issued another `VSX20` on every requested vision change, and issued a further `VSX20` on entering decloak while clearing the fake ID. Thus none of the sustained instances was ever released by the player code.
- **R115 correction:** `do_predo` now allocates with existing `TFX()` to retain the genuine logical handle, calls `StopLoop()` on the prior handle before starting a new vision cue, and calls `StopLoop()` when entering decloak instead of starting an extra loop. FullSynth is allowed to play its native ending; no artificial silence, new sound IDs, or priority changes.
- **Unchanged behavior:** Original vision VMODE/X_FADE table, per-mode cycle input, frame countdown, invisibility flag expiry, animations, combat and level ambience. All previous working systems from R97 onwards are preserved.
- **Verification:** GCC and Clang targeted cloak/voice-lifecycle regression now asserts sound starts and releases match across all five vision modes, idle ticks, exit and reactivation. A live Jaguar-vs-PC audio capture is not yet complete; mark auditory parity as open.
- **Pending:** Smart Disc player-impact audibility in live gameplay and source-proven enemy pain/reaction conditions remain under investigation. Maintain complete history and current-only GCC+Clang+source+notes+addendum packaging, with Linux executable bit `0755` and no older ZIPs.

## Q. R116: Window-resolution 3D fullscreen software-renderer performance

- **User report:** The enhancement `Window-resolution 3D` causes noticeable lag when the PC window is maximized. Maximized with the enhancement disabled remains smooth.
- **Source-backed cause:** R115 `pc_video_x11.c` targets `world_fb` with `present_w × present_h` pixels when this enhancement is on, whereas disabled mode renders `fb` at original 320×228 then enlarges for X11. `software_renderer.c` evaluates floor texels, per-screen-column wall and door rays, per-pixel occlusion, AMPs and native HUD composition every presented frame (currently 60 Hz target). Higher window area causes sharply more software CPU work. The original 10 Hz Jaguar simulation is not the source of this scaling behavior, and changing its cadence would compromise authenticity.
- **R116 change:** Parallelize only independent **host rendering** scanline and wall-column regions when at least 640×480; use up to four threads, always join before original sprites/HUD and any next frame. Ensure every depth-buffer entry and pixel is owned by one thread. Retain serial native-resolution rendering. Add an equivalent MAZE2 signed source-row DDA for tall columns to avoid division in the inner wall pixel loop, plus bounded texture-sample direct indexing and inline *identical* Jaguar CRY low-byte saturation. No changes to the original CPU game logic, collision, input, VMODE, sound, render order, dimensions, filtering or per-scene art.
- **Validation:** New exhaustive row source-coordinate test compares DDA with original integer division over positive/negative visible offsets, projected heights and 3200 rows. Synthetic whole-frame baseline-vs-R116 checksums match at 320×228, 1280×912, 1920×1080, 2560×1440 and five viewpoints at 960×684. Strict compiler builds and full regression suites recorded in R116 verification. No port diagnostics/instrumentation patches added.
- **Benchmark caveat:** Shared host timing is noisy, and measured improvements do **not** establish 60 Hz at large maximized resolutions. Do not claim GPU acceleration or universal absence of lag. At extremely high resolutions the software raycaster may still be too expensive; a faithful accelerated rasterizer would be separate work, not an arbitrary resolution cap or altered gameplay speed.
- **Ongoing fidelity work:** The real gameplay Smart Disc impact audibility problem and original Jaguar enemy pain-state conditional logic are not changed. Preserve R97–R115 working systems, dual compiler Linux packaging, cumulative addendum and old-release ZIP exclusion.


## R117 — Alien contact audio, Predator equip/decloak, optional high-resolution texture arithmetic

- Player Alien claw/bite/tail contact: **CLAW2** on actual hits; remove R113–R116 mistaken NALN1/NALN2 player contact cues. Preserve attack-start sounds, damage, miss handling and original NPC sound sequences.
- Predator shoulder-cannon selection: play **MOTOR** on actual equip, distinct from **ROCKE** projectile fire; informed by retail-derived Predator ranged attack command sequence.
- Predator cloak transition: reverse R115's unintended loss of the decloak cue. Stop the continuing loop, trigger another **VSX20** for decloaking, and release the new loop without allowing a permanent background hum. Do not change five vision modes or cloak state timing.
- High-resolution floor raster: remove redundant texture-fraction floor evaluations, retaining pixel-identical results in tested synthetic scenes. More acceleration remains needed; refrain from claiming solved maximized-window performance.
- Retain the remaining **Smart Disc impact** gameplay-audibility gap and **enemy pain-state** parity project as unfinished.
- See `R117_RELEASE_NOTES.md` and `R117_VERIFICATION.md` for exact tests, limitations and source locations.


## R118 — Enemy Marine lost-target search and combat-state integration

- **Confirmed R117 gameplay bug:** `chase_player` switches an enemy Marine to `lostplayer` when the Predator is cloaked and outside detection range. The previous `lostplayer` implementation immediately called `amp_chase_target(..., allow_combat=1)` instead of running the source-derived redirected search movement. That re-entered the same invisibility acquisition gate, reset the Marine's `amp_fseq` search heading/countdown, and prevented the Marine from advancing along the selected search route. The Marine's alternating-tick gate incidentally stopped recursive stack overflow, but left the search behavior stalled.
- **R118:** `lostplayer` dispatches the existing, collision-checked source `amp_chase_target(..., allow_combat=0)` move path. This retains original search-direction selection, countdown, human 46-width SafePos geometry, original half-rate Marine update timing, close-range `AMP_PHIT` detection, chase reacquisition when visible or detected, energy and stun checks, and other actor AI. The `allow_combat=0` flag also prevents concealed targets from entering ranged attack while searching. No authored game physics or damage values are changed.
- **Regression:** Dedicated native enemy-Marine state test: distant cloaked search advances; search direction persists; contact doesn't fire concealed-target attack; decloaking returns to ordinary chase; proximity establishes `AMP_PHIT`; normal production chase selects both pulse and flamethrower branches using the Jaguar TOM gate and second beam read; flamethrower creates four authored deferred shots and sets global projectile occupancy. Same test fails on R117 at the formerly stalled search step, passes on R118.
- **Scope:** The separate enemy pain/recoil chance fidelity discrepancy (user-reported pain after every hit) remains unmodified and is the next requested gameplay task. The Marine TOM HC/VC emulation is a timing approximation and has not yet been validated against Jaguar cycle traces. Live Jaguar frame-by-frame Marine behavioral equivalence remains pending. Do not assert complete hardware parity from passing regression tests alone.
- See `R118_RELEASE_NOTES.md` and `R118_VERIFICATION.md` for packaging, full regression, original-ROM startup and limitations.


## R119 — Alien player Marine cocoon completion and Alien campaign verification

- **User report:** Alien player could not cocoon Marines during an ordinary Alien campaign. R118 had the source-derived `AMP_STUN` flag, `stun_mode`, `stun_death`, `MakeCocoon`, maturation, HUD indicators, saving, `UseCocoon` and same-level revival paths; however the **actual cocoon transition never emitted the original required HUD messages**. Those messages (`COCOON THE ENEMY`, `COCOON COMPLETED`, `COCOON FAILED`) existed in `hud_message.c` and were connected to PC runtime IDs 7/8/9 but nothing called them. The user received no instructions or success/failure response during the critical close-range interaction.
- **Original manual corroboration:** Jaguar manual's Alien Arsenal/Cocooning section specifies claw–tail–claw in rapid succession followed by walking across the stunned Marine before the body can become a cocoon, gestation (up to three) and resurrection at the newest mature cocoon. AtariAge original manual transcription: https://www.atariage.com/manual_html_page.php?SoftwareLabelID=1060 ; retail walkthrough cross-check: https://gamefaqs.gamespot.com/jaguar/586871-alien-vs-predator/faqs/62711/cocoons .
- **R119 correction:** restore those three *existing, Jaguar-authored* HUD messages at the precise successful/failed states of `src/game/amp.c`: entering `stun_death` after the health/stun/invalid-location guards signals ID 7; a confirmed body-proximity cocoon creation signals ID 8 after `MakeCocoon` / `COCOX`; exhaustion of the three-cocoon limit signals ID 9. No extra sounds or artwork, damage chances, weapon stats, enemy pain-state or movement changes were made.
- **Normal Alien attack flags:** `src/game/mazescrn.c` retains Jaguar's tail-toggle STUN, claw-preserve STUN and bite-clear STUN behavior, only after a confirmed shot hit. `test_species_weapon_cycles` now asserts those distinctions. The source-derived numeric health and attack-fatigue calculations remain untouched. A fatal tail strike can still kill normally before the stun state (source behavior); a valid cocoon sequence requires the Marine to enter the stunned state before the follow-up finishing claw.
- **Real cocoon lifecycle regression:** `tests/test_alien_cocoon.c` compiles the actual AMP+HUD implementations and simulates claw/tail/claw damage and flag transitions, Marine knockdown, close-body proximity requirement, host HUD messages, one-shot `COCOX`, cocoon creation, exact 70-tick growth frames until maturity, successful `UseCocoon` restoring health and selecting the recorded level/location (including cross-level revival), and the maximum-three-cocoons failure branch. The new test fails against unmodified R118 because `COCOON THE ENEMY` was not emitted; it passes in R119. No diagnostic behavior is added to production.
- **Already present and preserved:** original Alien claw/tail/bite controls and user-corrected sound mappings, airduct campaign routing, Queen liberation and ending handlers, three ROM-backed cocoon indicator sprites, HUD incubation, persistent cocoon save records, in-level transformation, re-entry to same/other level on respawn, native 10 Hz simulation. The remaining original Marine pain-state fidelity issue is **deliberately unchanged**.
- **Limit:** test coverage confirms these source state transitions, not a complete non-cheat Alien or Predator campaign on the user's own machine. A full live run is still required, especially around combat timing, death, level transfers, HUD rendering and ending. Report any new gameplay divergences rather than adding speculative rules.
- **Packaging:** complete current R119 source, GCC and Clang Release x86_64 Linux executables (`0755`), current release notes/verification and cumulative R1–R119 addendum. Never embed commercial ROM, copyrighted game resources, prior release ZIPs, private caches, save data or diagnostic patches.


## R120 — Alien real-hit, cocoon save/reload and resurrection verification

- **Nature of revision:** verification and source/tests only. The R119 production game code is unchanged. Byte-for-byte comparisons of 171 packaged source, include, tool, CMake and build-definition files against the R119 source ZIP found no differences. R120 does not claim to fix a new runtime defect.
- **Why:** R119's cocoon lifecycle regression called the AMP Marine-state functions with manually adjusted health and simulated stun. It did not prove that a player-controlled Alien's real hitscan, weapon damage, and STUN flag changes led to the same lifecycle.
- **New `tests/test_alien_real_hits.c`:** Links the real player `TestSpark()` hit geometry and Marine energy mutation, original Alien first-person `new_weapon()`/`fire_wep()`/`process_shot()`, live AMP chase/stun/stun_death functions, and the HUD cocoon logic. It drives a full-charge **claw -> tail -> claw** combination on a target Marine, verifies the exact 30/20/30 damage and tail STUN flag behavior, knocks down the Marine, enforces proximity, creates the cocoon, and checks the HUD messages. No synthetic shot callback or production diagnostics are used.
- **Persistence:** The same regression matures a cocoon, invokes original `MakeSave(-1)` for the 20-byte cartridge save record, reloads it through `InitCocoons()`, and invokes `UseCocoon()` to restore full Alien health and recorded position/level. A separate two-cocoon scenario confirms the source's oldest-slot priority on resurrection and preservation of a newer, immature cocoon. This clarifies an imprecise R119 reference to the 'newest' cocoon: the original restored record at index 2 is the oldest and is the one checked.
- **Compiler verification:** Both full GCC and full Clang source regression suites passed with the new test registered. Strict GCC/Clang Release executable builds passed. No `AVP.jag` is present in this current sandbox, so no new retail-ROM-backed frontend startup test or end-to-end live Alien campaign playthrough is claimed for this revision.
- **Remaining:** the user's full Alien and Predator gameplay playthroughs; separately requested conditional enemy pain/recoil fidelity; Smart Disc impact audibility; maximal-window high-res 3D performance. Avoid speculative damage or random pain rules without verified retail source.
- **Packaging:** current complete source and tests, both x86_64 Linux Release executables (`0755`), R120 release notes and verification, updated complete R1–R120 addendum. No commercial ROM, generated game assets, private caches, diagnostics, or older-release ZIPs.


## R121 — Original enemy pain/recoil timing and state source audit

- **Prompt and fidelity goal:** the user observes enemies visibly flinching on every damaging shot in the PC port and recalls that this was not the original Jaguar behavior. Investigate rather than invent a recoil probability or weaken original AI.
- **Recovered C reference:** the original C reconstruction archived under `Alien-V.S.-Predator-Atari-Jaguar-C-Decompilation-main/src/game/amp.c` and R120's production `src/game/amp.c` use the same ordinary hit-reaction conditions: actor `energy < oldenergy` while in selected chase/attack modes. There is **no unconditional universal pain-state transition and no demonstrated random chance**. Some attack modes interrupt on damage (Alien close attacks and enemy Marine ranged setup); others do not (Predator close-fight). Human tail STUN enters its cocoon path *before* generic recoil.
- **Snapshot rule:** `UpdateAMPs()` updates each actor's `oldenergy=energy` when global `entime==0` on its eight-update cycle, before that actor's mode executes. The recoil handler sets `AS_KNOCKBACK`, timer=2 and recovery mode; it does **not** reset `oldenergy`. R82 had previously removed a PC-only reset so the original eight-step rule was preserved. The Queen has a distinct lock-state delay path.
- **New test:** `tests/test_enemy_recoil_fidelity.c` exercises all four ordinary recoil-capable creature types with/without an energy drop, the original eight-update snapshot, the stunned Marine's priority over generic recoil, and Alien versus Predator melee interruption differences. Both GCC and Clang strict compilations and full suites pass. Tests are **test-only; no runtime instrumentation or production behavior change**.
- **What is NOT established:** neither the retail 68000 runtime execution trace nor a paired frame-by-frame Jaguar gameplay capture is available to decide whether the user's symptom comes from AI state/tick scheduling, scene presentation, or a discrepancy in the reconstructed reference. Because the archived C branch conditions already match R120, there is **no source-backed basis** to add a random chance or suppress a valid reaction. R121 does **not** claim the user's observed pain-animation problem is fixed. The next needed evidence is the original retail ROM 68000 state trace or synchronized gameplay footage, focusing on species, attack state, 8-tick phase, and displayed animation.
- **Gameplay preservation:** the packaged production source is unchanged from R120; the Alien cocoon and Marine cloaked-search changes and all existing rendering, audio and control enhancements remain intact. No downloaded ROM or commercial assets are bundled.
- **Verification:** GCC/Clang strict Release builds pass; both complete regression suites pass, including new state and timing tests. Retail ROM startup and a complete Alien/Predator campaign playthrough were **not run in this session** because original `AVP.jag` was unavailable.
- **Other open issues:** live Smart Disc contact-audio audibility; further large-window high-resolution rendering performance; original pain reaction visual/runtime parity; complete Alien/Predator campaign playthroughs.


## R122 — Optional high-resolution first-person overlay compositing

- **User objective:** Continue progress without altering the original Jaguar gameplay or already-working Alien cocoon, enemy door handling, Predator mechanics, HUD and controls. The maximized PC window's optional software 3D resolution remained an open performance issue.
- **Precise host bottleneck:** `overlay_first_person_scaled()` already rendered original 320×228 first-person OP/USE overlays into native scratch buffers, then visited every target framebuffer pixel to compare that native texel before/after. At 2560×1440 this meant 3,686,400 destination coordinate projections/comparisons each rendered frame, even if the sprite occupied only a small fraction of the image. The technique also performed per-pixel integer divisions.
- **R122 fix:** Keep the original native pre/post scratch and OP drawing unchanged. Replace only the final destination-pixel compare with rectangle writes for changed native source pixels. Invert `floor(x×320/W)` and `floor(y×228/H)` using source cell edges `ceil(i×W/320)` and `ceil(j×H/228)`. The regions are disjoint, so source-cell writes do not overlap or alter untouched world pixels. No source data, palette, animation state, or other render pass is modified.
- **Regression:** `tests/test_overlay_scale_composite.c` literally retains the pre-R122 full-destination reference algorithm. Its deterministic 12-size × 7-pattern matrix covers unchanged, sparse, dense, fully-changed, non-integer-scale, smaller-than-native, and large desktop screens up to 3440×1440. All output pixels are identical on GCC and Clang. Other original source regression suites, including Alien weapon hits/cocoons and R121 recoil, both PASS. Strict GCC/Clang Release builds PASS with four build workers.
- **Certainty boundaries:** This reduces work specifically in optional high-resolution weapon/USE composition. No measured maximized full-game FPS, original-ROM boot, retail GPU pixel capture or Jaguar reaction trace was available in this environment; the feature is not claimed to eliminate all raycaster costs. The recoil presentation difference and Smart Disc live impact-audibility are **still open** and must not be modified speculatively.
- **Distribution:** R122 source and GCC/Clang x86-64 executable Linux builds (0755); R122 notes, R122 verification, full historical addendum R1–R122; source-only ZIP as an alternative. No older ZIPs, commercial ROM, commercial media assets, player files, private caches or diagnostics.


## R123 — Original single-hit repeated recoil timing confirmed, without gameplay changes

- **Reason for re-audit:** The user reports apparent excessive enemy flinching and asks to settle the original-fidelity question. The R121 source check had not advanced repeated recoil through a complete eight-step snapshot cycle. R123 performs that missing deterministic state-machine check.
- **Original source evidence:** The R82 audit of retail 68000 routines observed energy/oldenergy comparisons at `$15726–$1572E` and `$157EE–$157F6`, and recoil entry at `$1742E` without resetting `oldenergy`. The preserved Jaguar C reconstruction and PC `src/game/amp.c` use the same conditions in the reviewed recoil/recover/chase paths. No random recoil chance was found or invented.
- **Mechanism discovered:** One hit immediately after a health snapshot sets `energy < oldenergy`. Recoil is entered at **update 1** (knockback timer 2); updates 2 and 3 recover to chase, which can then re-enter recoil at **update 4**. A further two-step recovery allows another knockback at **update 7**. At **update 8**, `UpdateAMPs()` synchronizes `oldenergy=energy` before dispatching the active mode. By update 10 there is no further knockback from the old hit. This is a deterministic outcome of the original eight-update health snapshot and original two-step recovery, NOT a per-hit random chance, a PC-only overlay, or evidence of three separate incoming shots.
- **Scope qualification:** Other attack modes and hit phases have different timing and may not show the same sequence. The Marine tail STUN takes priority over standard knockback; Predator active close melee and Alien melee have different interruption handling. A visual Jaguar-vs-PC recording is still needed to confirm that any particular reported on-screen behavior follows this state path. No claim of pixel-perfect or frame-for-frame Jaguar recoil rendering is made.
- **Test-only change:** Extended `tests/test_enemy_recoil_fidelity.c` to use actual `UpdateAMPs()` over 16 ticks after ONE damage event with each of four original recoil-capable species. Assert exact re-entry/recovery and eighth-tick snapshot. No diagnostics, artificial probabilities, changes to runtime enemy handling, or host render/audio edits.
- **Binary evidence:** Strict GCC/Clang Release builds PASS and their executable SHA-256 hashes are **both identical to R122**, proving that this release does not change either production build's bytes. Both full compiler regression suites PASS. The original commercial ROM was unavailable here; ROM-backed startup and side-by-side hardware animation comparison are NOT claimed.
- **User Smart Disc verification:** Predator Smart Disc impact audio is confirmed working in the user's actual gameplay as of this exchange. Historical notes that say this audio is open are superseded; the precise earlier version of the fix is unknown. Leave the working implementation untouched.
- **Remaining:** Optional high-resolution 3D performance measurements/optimizations, complete Alien/Predator campaign user playtesting, and any future separately demonstrated original-vs-host visual discrepancies. Do not reintroduce R81's instantaneous oldenergy reset or guess a recoil chance to address a perceived animation frequency.
- **Packaging:** Entire current source, GCC and Clang Linux x86-64 Release executables (`0755`), R123 notes and verification, updated R1–R123 addendum, no old release ZIPs or commercial ROM/audio/graphics assets.


## R124 — Exact clip of offscreen projected AAF sprite iteration

- **Goal:** Continue optional high-resolution software-renderer optimization without interfering with original Jaguar rules or introducing lowered detail. Full-window software 3D remained costly despite earlier host optimizations.
- **Identified waste:** `draw_amp_sprite()` calculated a projected source-column `[x0,x1)` and a projected texel `[y0,y1)` and scanned them even when ranges lay outside the host framebuffer. The old inner loop discarded those iterations after checking `sx<0||sx>=width` and `yy<0||yy>=height`. With nearby and edge-of-screen sprites, many discarded samples could be visited repeatedly.
- **Exact change:** Add a small host-only `avp_gpu_sprite_clip_span()` helper in the existing nearest-neighbour sampling header. Apply it to the X bounds before `for(sx=...)` and the Y bounds before `for(yy=...)`, returning/continuing when clipped range is empty. Retain the original `floor`/`ceil` projections, minimum one-pixel destination-span rule, inverse nearest-neighbour centre tests, zero/transparent source pixels, solid-wall z test, occlusion depth test and source-column draw order. Only **previously skipped offscreen loop indices** can disappear. No gameplay/AMP/weapon/asset logic changes.
- **Exactness regression:** `tests/test_sprite_span_clip.c` draws deterministic synthetic sprites using **both** the original inner-loop screen bounds and the R124 preclipped bounds, comparing every output pixel. Eleven resolutions (160×114 through 3840×2160) by sixteen scenes (including fractional/minified/large magnified projections, all four offscreen directions, partially out-of-view X/Y, synthetic transparency and occlusion) yield **176** byte-identical full-frame cases. Both GCC and Clang strict regression suites pass, along with earlier recoil/cocoon/overlay regressions.
- **Build verification:** GCC and Clang strict Release `avp_pc` builds pass (`-j4`), no added diagnostics. The full GCC/Clang test runners should not be invoked *simultaneously* because their historical `/tmp/test_*` executable names collide; the first GCC attempt stopped on `Text file busy`, and sequential GCC rerun was PASS. Existing Clang `.avp_game_state` PROGBITS linker note remains. Public-tree and architecture audits PASS.
- **Scope limits:** The simulated pixel comparison proves the nested-loop visibility invariance for the tested cases, not a GPU hardware capture, ROM-backed launch, full game FPS guarantee, or completed Predator/Alien playthrough. CPU raycasts and full-res wall/floor rendering can remain expensive. The user-confirmed working Predator Smart Disc impact sound is not touched. Original recoil repeated reactions, Alien cocoon/resurrection, saves, enemy door behavior, Queen confinement, control settings and other established features are unchanged.
- **Packaged:** latest complete source plus test, strict GCC/Clang Linux x86-64 executables with mode `0755`, new R124 release notes/verification, this cumulative R1–R124 addendum; a separate source-only archive. Exclude all old release ZIPs and proprietary ROM/media extracts, caches, saves and private Ghidra data. Preserve credits/licensing.


## R125 — Exact in-bounds floor/ceiling cell conversion at host resolution

- **Goal:** Continue the requested pixel-identical optional Window-resolution 3D performance work, leaving original Jaguar simulation, sprites, enemy AI, doors, weapons, save data and player settings unchanged. R124 already clips offscreen sprite loops; R125 targets another independent render-pass cost.
- **Identified hot operation:** `avp_floor_rows()` previously called `floor(wx)` and `floor(wy)` to form integer maze indices for every high-resolution output pixel, and then skipped the pixel if either index was negative or outside `mw,mh`. Every visible map tile has nonnegative world coordinates strictly less than the map dimensions (both at most 64), so conversion to `int` truncates to exactly the same tile as `floor` for those coordinates. Any off-map pixel was already left unchanged by the original branch.
- **R125 precise change:** Add `include/jaguar/avp_gpu/floor_cell_sampling.h` containing an inline validity check on the two `double` coordinates, followed by casts only for valid tile coordinates. Use this only in the floor/ceiling pixel loop of `src/jaguar/avp_gpu/software_renderer.c`. Preserve exact `wx += wxstep`, `wy += wystep` sequence, fractional texture-coordinate computation from returned tile integers, CRY shading, flat rotation, wall raycast and visual-compositing paths. There is no new renderer mode, precision loss, lower-detail fallback, platform-specific vector trick or original Jaguar gameplay edit.
- **Regression:** New `tests/test_floor_cell_sampling.c` runs direct boundary checks over the original conversion and R125 helper, then compares full synthetic floor/ceiling output for 8 frame sizes × 8 viewpoints/map geometries (64 full frames per compiler), including negative ray coordinates, outside-map camera positions, very small maps, and 3840×2160 rendering. Both GCC and Clang targeted tests, all source regressions, and strict CMake Release builds pass; four compiler jobs per build. Existing Clang `.avp_game_state` linker section warning is unchanged. Architecture/public-tree audits pass.
- **Scope of certainty:** Source-level algebra plus deterministic full-frame comparisons establish same tile selection and identical synthetic output for the tested frames, but **not** an end-to-end Jaguar hardware framebuffer match or an actual live-game FPS improvement. No user-owned `AVP.jag` or retail footage was available in this environment, so full user campaign verification remains outstanding. No diagnostic instrumentation was inserted.
- **Existing gameplay preserved:** R123 original eight-tick enemy energy snapshot, two-update knockback recovery and potential repeated reactions to one hit; Alien full cocoon/resurrection lifecycle; Queen room restriction and normal enemy pathing; Predator cloak/vision, and Smart Disc impact audio (user-confirmed working); all host control, sound, HUD and save features remain untouched.
- **R125 package:** Current complete source, tests, GCC/Clang x86-64 strict Release executables with 0755 executable mode, notes and verification, and this cumulative history R1–R125. No earlier ZIPs, commercial ROM/assets/audio, player saves, private Ghidra images or generated caches.


## R126 — Predator Medkit audio handle lifetime (RE #17, 20 October 2026)

- **User symptom:** Activating the Predator Medkit leaves the healing sound looping forever; further uses stack the sound. Opening pause/Options happens to silence it. User has not yet confirmed the release fix live.
- **Defect:** In `src/game/mazescrn.c::PXFades`, the PC port sent `AVP_FX_PMED3` via `o->play_sfx` and assigned `medpak_ID=1` instead of storing the issued voice handle. At the end of the original Medkit fade, it only cleared that Boolean, with no matching `StopLoop`. The host FullSynth's looping voice therefore continued independently. This is an audio-resource lifetime defect, not permission to alter Medkit healing mechanics or cue identity.
- **Direct fix:** Use existing AVPSOUND `TFX(AVP_FX_PMED3)` and retain its nonzero, nonfailure return handle; on the already-existing fade-to-zero boundary call `StopLoop(medpak_ID)` and clear it. On `InitPXFades`, unloop any prior retained handle to prevent reset orphaning. Failed voice allocation does not prevent healing and is eligible for retry. No global sound kill or synthesized sound replacement. This repairs the hosted lifetime; no new 68000 ROM runtime trace is claimed, and the public C reconstruction had also reduced `medpak_ID` to a Boolean.
- **Additional regression work:** `tests/test_pred_medkit_audio.c` links production `PXFades` and real `DoEffect`/`StopLoop`, exercising continuing healing, quick toggle, explicit fade release, a second session, exhausted Medkit, player reset, and priority-saturated allocation with retry. No in-game diagnostics, gameplay probability adjustments, or behavioral compatibility hacks. The test asserts unchanged 10 Medkit charge -> 60 health per tick and checks per-handle releases.
- **Verification:** Both targeted and complete GCC/Clang suites pass, strict GCC/Clang Release executables build, architecture and no-commercial-content audits pass. Canonical `AVP.jag` was unavailable, so no live audible Medkit test or complete campaign playthrough was performed. User playtest required to confirm audio termination.
- **Preservation:** R125 high-resolution floor/sprite improvements, R123 original recoil timing, R119/R120 Alien cocoon lifecycle, working Smart Disc impact cue, original 10 Hz tick, all existing settings, saves and features unchanged. Release carries only complete current source + current GCC/Clang `0755` Linux executables, notes, and updated complete historical addendum; no old ZIPs or ROM/media.

## R127 — Prebound per-flat image pointers for high-resolution floor/ceiling pixels (RE #17, 20 October 2026)

- **Problem:** R125's verified in-bounds floor tile conversion still selected `flat_file[flat]` and reread `state->panel_tex[file].rgb` for every visible high-resolution floor or ceiling pixel. Although these mappings are resolved once per frame and cannot change during the parallel host floor raster, the inner loop repeated a file-index lookup and texture availability check.
- **Targeted change:** Replace the floor-only pass's temporary `int flat_file[256]` mapping with `const AvpGpuRgbImage *flat_tex[256]`, initialized once before dispatching floor raster worker spans. Each authored flat code now points directly to the *same* loaded image or `NULL` if the original mapping/loaded-image check failed. The per-pixel code still obtains the same authored flat code, uses the same `flat_rotation[]`, computes the same `wx/wy` and texel coordinates, and invokes the same `sample_tex_shaded`. Wall/sprite drawing, Jaguar 10 Hz state, Medkit audio, original recoil and Alien cocooning remain unchanged.
- **Exact output regression:** Added `tests/test_floor_texture_prebind.c` comparing the actual compiled `avp_floor_rows` against a literal R126 pixel-loop reference, with independent synthetic maze tiles and texture contents. Six framebuffer sizes × four camera poses/directions = 24 complete pixel-equality comparisons on each compiler, from native 320×228 to 3840×2160, including opaque/missing textures, rectangular vs. square textures and all rotation values. Test-only synthetic shade function is common to both paths; the real renderer's texture-coordinate math and `sample_tex_shaded` implementation are exercised. Targeted GCC/Clang tests PASS. Complete GCC/Clang regression suites PASS.
- **Build/audit:** Strict GCC and Clang Release x86-64 executables PASS using up to four compiler jobs; familiar Clang `.avp_game_state` PROGBITS notice unchanged. Architecture and public-release no-proprietary-content audits PASS. Full release includes current entire source, tests, both Linux ELF binaries with executable permission `0755`, new R127 release notes/verification and the cumulative R1–R127 addendum; no older ZIPs, commercial ROM/media, caches or private game data.
- **Honest limits:** No measured live 4K gameplay FPS gain and no original-Jaguar pixel capture or ROM-backed boot test in this session. The R126 Medkit healing loop ownership fix is still waiting for the user's listening/playtest confirmation. Predator Smart Disc impact audio is confirmed working by the user. Full Alien/Predator campaign playtesting remains outstanding. Avoid speculative changes to original gameplay and refrain from diagnosing an unchanged subsystem as a regression.

## R128 — Native TOM video span expansion for Predator RGB16/RGB24 (RE #17, 20 October 2026)

- **Problem:** After special-vision rendering and QCONV packing, the optional high-resolution host compositor expanded original Jaguar native output word streams (320 for RGB16; 160 pairs for RGB24) across the destination row. R127 recalculated the `(x * native_width) / output_width` integer mapping for **every output pixel on every row** of either vision mode. This is purely presentation work; no original 68000 gameplay decision depends on it.
- **Change:** In `src/jaguar/avp_gpu/software_renderer.c`, invert this existing nearest-neighbour mapping into native-word **output span boundaries**, computing `ceil(i * output_width / native_width)` once per video frame. Each row's exact original native QCONV/RGB16/RGB24 samples are still produced from the same original destination pixels, in the same order and with the same quantization, and then expanded by their disjoint contiguous spans. A zero-width span is allowed when the output is smaller than the native video raster. The bounds use 64-bit intermediate arithmetic to preserve the old integer mapping on nonintegral and ultrawide sizes. No native resolution, Jaguar image buffer, chroma, or timing rules are changed.
- **Strict parity checks:** `tests/test_pred_vmode_native_spans.c` calls the **actual R128 production `present_predator_vmode()`** and compares its complete output to a literal copy of the **R127 original two-mode conversion and per-pixel expansion**. 15 output sizes, 2 distinct synthetic color patterns, and 2 original TOM formats = **60 exact full-frame RGB comparisons per compiler**, spanning 1×1, sub-native, native, odd/noninteger, ultrawide and 3840×2160. Additionally, 0–1025 destination widths were checked directly against the original per-pixel index formula for both 160 and 320 native widths. GCC/Clang targeted tests PASS. Both complete regression suites PASS, including Medkit audio/FullSynth, Smart Disc/gameplay, cocoon/persistence, original recoil and other prior rendering tests.
- **Build/publication:** Strict GCC and Clang Release x86-64 executables PASS, using `-j4`, with only the previously known Clang `.avp_game_state` linker warning. Architecture and no-commercial-asset audits PASS. Compared with the original R127 ZIP, the **only changed production file** is `src/jaguar/avp_gpu/software_renderer.c`; the only other source changes are a new parity test and its registration in `tests/run_tests.sh`. Retained current full source and both executable (`0755`) Linux builds, release notes, verification, and entire cumulative historical addendum; no previous ZIPs, private ROM/media, Ghidra caches or debug patches are bundled.
- **Limits and status:** This is a source-level host performance optimization, not a claim of measured in-game FPS gain or Jaguar-hardware video A/B parity. No private `AVP.jag` was present for a live end-to-end playthrough. R126 Predator Medkit healing audio fix remains regression-tested, not yet user-audibly confirmed. Predator Smart Disc impact audio is user-confirmed functional, and R123's source-faithful recoil behavior remains unchanged. Complete Alien/Predator campaign gameplay verification is still outstanding. All original Jaguar simulation/AI/door/cocoon/weapon mechanics, sound ownership, controls, cheats and saves are unmodified.


## R129 — Per-frame Predator TOM input-source column prebinding (RE #17, 20 October 2026)

- **R128 baseline:** The output-span expansion already avoids divisions over every high-resolution destination pixel. However, both RGB16 and RGB24 paths continued to recalculate which 320 native input columns should be sampled on **each** framebuffer row. The index expressions depend only on framebuffer width and Predator VMODE, not on row contents.
- **Targeted optimization:** In `src/jaguar/avp_gpu/software_renderer.c`, add `avp_pred_vmode_sample_columns()` to compute the exact previous 64-bit native input mapping once for the entire video frame. RGB16 gathers 320 single-word input samples; RGB24 gathers the same original 160 pairs in the same two-word order. The existing R128 destination span expansion, RGB/QCONV packing, source clamps and per-row sample reads remain identical. Zero-sized framebuffer dimensions perform no writes. **No game simulation or 68000 logic is touched.**
- **Independent parity:** New `tests/test_pred_vmode_sample_columns.c` preserves R128's literal per-row sampling implementation and compares complete produced frames against the actual R129 production video output. 18 geometry cases, two formats, two synthetic content patterns = **72 full-frame pixel equality comparisons per compiler**. An additional exhaustive 320-source-index mapping check covers **all integer output widths 1–4096** for both modes. Focused GCC/Clang PASS. The original R128 output-span parity regression also remains in the full suite.
- **Integration:** Full GCC and Clang game/render/audio regression suites PASS. Strict GCC/Clang Release x86-64 builds PASS with four compiler jobs, retaining the harmless previously-known Clang `.avp_game_state` linker notice. Architecture and public-source content audits PASS. Only production change relative to R128: `software_renderer.c`; test changes: the new test and its runner registration. Original gameplay code, Predator Medkit sound-handle fix, Alien cocooning, recoil, all controls/settings/saves, and working Smart Disc impact audio stay untouched.
- **Boundaries:** Fewer redundant host sample-index calculations are proven by source inspection; the **net live FPS gain has not been measured**. No proprietary retail `AVP.jag` was provided for a live gameplay boot, Predator sound listening check, or complete Alien/Predator campaign pass. Predator Medkit fix from R126 is regression-tested but not yet user-confirmed. The R129 full release retains only current complete source, both chmod-0755 Linux GCC/Clang builds, current notes/verification and the complete R1–R129 historical addendum; no older release ZIPs or copyrighted game media/data.


## R130 — Native terminal row composition for high-resolution windows (RE #17, 20 October 2026)

- **Source finding:** `avp_gpu_computer_present()` still rescanned the original 320×240 COMPUTER.S background, two optional indexed art objects and the transparent text layer **for every host destination pixel**, including repeated samples at 1920×1080 and 3840×2160. The overlay lookups and palette selection depend only on integer native `(sx,sy)`, not on output resolution or which destination pixel samples a native coordinate. This was redundant host-only work, not an original Jaguar gameplay rule.
- **R130 change:** In `src/jaguar/avp_gpu/software_renderer.c`, composite one 320-element native row for each newly encountered 240-row source coordinate and expand the row into destination spans determined by the exact inverse mapping `ceil(i * host_width / 320)`. Adjacent destination rows sampling the same native line reuse that row. Native columns mapping to an empty span on narrow windows are skipped. Background palette, both ordered transparent art overlays, and CPU text-plane alpha priority use the **same** prior expressions. No per-frame persistent cache, terminal state mutation, new art interpretation or nonretail fallback was introduced. The PC original 10 Hz gameplay tick, controls, simulated terminals and save state are unchanged.
- **Independent exact parity:** `tests/test_computer_native_composite.c` preserves the literal prior R129 per-destination-pixel terminal routine and compares its entire framebuffer with the actual new production routine for **five terminal/artwork conditions × nineteen window geometries = 95 full-frame comparisons per compiler**. Cases include inactive terminal, missing palette, loaded/short background, loaded/short artwork, both overlapping objects with transparent index 0, fully and partially opaque CPU text, 0-dimensional surfaces, narrow/odd native sizes, noninteger and ultrawide scaling, and 3840×2160. Additional checks prove the inverse sample span equals the original per-pixel `floor(x*320/w)` mapping for all destination widths 1–4096. Targeted GCC and Clang tests PASS, no ROM assets or diagnostics needed.
- **Complete verification:** All game, presentation, save, Medkit/FullSynth, cocoon/resurrection and recoil regressions PASS under GCC and Clang when run sequentially. Strict GCC and Clang Release Linux x86-64 builds PASS with `-j4`. The existing Clang `.avp_game_state` section-type linker warning remains unchanged. Architecture and public-tree prohibited-resource audits PASS. **The sole production source change versus R129 is `software_renderer.c`**; the new test and its test-runner registration are the only other code changes.
- **Preservation & uncertainty:** The Predator Medkit voice-release fix from R126 remains in place and regression-tested, but its audible live-game result awaits user confirmation. Smart Disc impact audio is user-confirmed working. No Alien/Predator full campaign playthrough or real windowed terminal-FPS measurement was performed because canonical user `AVP.jag` was unavailable. Exact synthetic framebuffer agreement is not proof of total Jaguar hardware video fidelity or a measured FPS gain. No copyrighted ROM, assets, private Ghidra workspace, saves, caches or old release ZIPs are redistributed.
- **Packaging:** Complete current source and cumulative R1–R130 project addendum, R130 release notes and verification, both strict GCC and Clang executable x86-64 Linux files with POSIX `0755` permissions, plus a separate source-only ZIP. Maintain original rights, third-party attribution and full project history.

## R131 — Host terminal repeated-display-row framebuffer reuse (RE #17, 20 October 2026)

- **Baseline and opportunity:** R130 removed repeated 320×240 artwork/text interpretation at higher resolutions, but `avp_gpu_computer_present()` still performed the complete native-to-host horizontal span expansion on every output row. At host heights greater than the original 240 source lines, many consecutive output rows map to the same source row. Their completed output must be identical because the terminal state remains unchanged within one call.
- **Host-only change:** For a destination row with the same source `sy` as the previous displayed row, copy the previous completed output row with `memcpy` and skip all horizontal span writes. Retain R130's original native artwork/background/ordered overlays/text composition and inverse nearest-neighbor span arithmetic whenever the source `sy` changes. Repeated rows are only copied after an initial composed row; zero-sized frames still return without writes. This neither caches UI state across frames nor affects cartridge terminal behavior.
- **Three-way parity regression:** Expanded `tests/test_computer_native_composite.c` to call the retained R129 per-pixel reference, a verbatim R130 native-row compositor, and actual R131 production for the same 95 frame cases per compiler (five synthetic artwork/text states times 19 frame geometries, including 4K and ultrawide). Every framebuffer matches exactly under GCC and Clang; column span validation for all output widths 1–4096 also passes.
- **Integration:** Complete GCC and Clang test suites PASS; strict GCC/Clang Release builds PASS. Architecture and prohibited-commercial-assets audits PASS. Sole production source edit relative to R130: `src/jaguar/avp_gpu/software_renderer.c`; the existing compositor test changes, without new developer instrumentation. The Medkit, Smart Disc, cocoon, recoil, save, door, collision, control, and original 10 Hz simulation code is unchanged.
- **Evidence limits:** This demonstrably avoids redundant span expansion for repeated source rows but **does not establish a live FPS gain**. No retail Jaguar ROM startup, full Alien/Predator playthrough, or Jaguar hardware video A/B occurred in this environment. The R126 Predator Medkit audio fix remains regression-tested but awaits player hearing confirmation; Smart Disc impact sound remains user-confirmed functional.
- **Release requirements:** Current complete source, cumulative R1–R131 addendum, current R131 release/verification notes, both executable x86-64 GCC/Clang builds (`0755`), source-only alternative. Preserve source/asset credits and licensing; exclude old release ZIPs, commercial cartridge/audio/graphic payloads, personal saves, build caches and diagnostic patches.

## R132 — Exact shaded wall texel reuse at high host resolutions (RE #17, 20 October 2026)

- **Source performance finding:** In R131, `draw_wall_seg_shift()` computes Jaguar-authored wall-source rows and CRY/Y-shaded RGB for every visible output row. At high output resolutions a projected wall column often repeats the same source texture row for many destination pixels; unchanged `source_tx`, texture, and shade mean the computed color is identical. The R131 sampling and depth equations are not incorrect, merely repeated more often than needed.
- **One-file host optimization:** Cache the prior mapped source texture row `ty` and the exact color returned by `sample_tex_shaded()` within the *one wall-segment invocation*; recalculate only when `ty` changes. Retain both long-wall DDA and short-wall source-row paths, the existing per-pixel occlusion-depth gate and depth-write timing, clipping, fallback when CRY data is absent, texture coordinate clamping and all original GPU/Jaguar game code. No persistent cache, new renderer behavior, or source texture changes. No Medkit, Smart Disc, Alien campaign, control, original recoil, door, save, or 10 Hz gameplay changes.
- **Exact differential regression:** New `tests/test_wall_texel_reuse.c` includes the R131 wall function unchanged except for a test-only symbol rename. Compared with the actual R132 function for 7,200 wall-segment scenarios per compiler, across original 320×228, 853×480, 1920×1080 and 3840×2160 framebuffers, 16/128-square RGB and CRY16 textures, ten projected heights up to 16,384, three source vertical offsets, five shades, clipped and nonclipped spans, and valid/absent/incompatible per-pixel occlusion. The *entire final framebuffer and depth buffer* match R131 under both GCC and Clang. Both complete regression suites and both strict Release executable builds PASS.
- **Safety and verification:** Architecture/public-content audits PASS. The only changed production source is `src/jaguar/avp_gpu/software_renderer.c`; added test and test-runner entry only. No debugging instrumentation or commercial copyrighted assets bundled. R126 Predator Medkit audio fix remains regression-tested, not independently heard in live playback; Smart Disc impact audio remains user-confirmed working.
- **Remaining:** Live maximized-window FPS measurements, full Alien and Predator campaign playthroughs, and player confirmation that repeated Predator Medkit use no longer leaves overlapping healing sounds. No retail ROM or direct Jaguar hardware A/B was available in this environment, so R132 does not claim those verifications or a measured frame-rate improvement. Preserve any known original-fidelity boundaries from earlier entries.
- **Distribution:** Latest complete source and its full historical record, GCC and Clang executable Linux x86-64 builds (mode `0755`), R132 release/verification notes, source-only alternative. Exclude old release ZIPs, commercial ROM, extracted media, saves, build caches, private decomp projects and diagnostic patches; keep credits/licenses intact.


## R133 — Native AAF sprite-column projection/color reuse (RE #17, 20 October 2026)

- **Performance opportunity:** After R124 sprite screen-span clipping and R132 shaded wall-source reuse, `draw_amp_sprite()` still repeatedly calculated the same vertical projection (`floor`/`ceil`), Jaguar CRY16-to-RGB conversion, and clipped vertical span for each X pixel mapped to the *same* AAF source column. Nearby enemy sprites occupy many high-resolution destination columns; these redundant calculations grow with output width while source image data remains unchanged.
- **Targeted host-only change:** For each AAF source column, assemble a 256-entry bounded stack table of projected row spans, converted color and an independent valid flag (with at most 255 entries used, as AAF `top`/`bottom` are signed 8-bit). Retain original source-column order, X/Y inverse nearest-neighbor centre tests, color-zero transparency **as determined from the original source CRY word**, clipping, z-buffer and portal occlusion tests. Separate validity is necessary because nontransparent source CRY may convert to black RGB (`0`). No persistent caches, source asset modifications, original Jaguar gameplay or timing changes, new renderer mode or fallback behavior.
- **Verbatim reference regression:** Added `tests/test_sprite_column_cache.c`, which includes actual production renderer source and a verbatim test-only symbol-renamed copy of **R132** `draw_amp_sprite()`. For **672 complete synthetic framebuffer cases per compiler**, at 320×228, 853×480, 1920×1080 and 3840×2160, different species/animations and sprite distances/scales, signed vertical offsets, empty and transparent AAF columns, CRY16 colors, wall z and absent/valid/incompatible occlusion, outputs are pixel-identical under GCC and Clang. This is regression code, not normal-game diagnostics.
- **Integration and audit:** Targeted GCC/Clang `-Werror` builds and regressions PASS. Full GCC/Clang source suites PASS when run in sequential head/tail segments (single-command GCC suite timed out before completing, but all its individual checks subsequently passed). Strict GCC and Clang x86-64 Linux Release builds PASS with `-j4`; existing Clang `.avp_game_state` section linker warning is unchanged. Jaguar architecture and prohibited-commercial-content audits PASS. Sole production edit relative to R132: `src/jaguar/avp_gpu/software_renderer.c`; new test and registration only.
- **Unchanged:** Original enemy recoil/old-energy snapshot, AI/doorways and Queen restriction, Alien cocoon lifecycle and save/revival, Predator weapons/cloaking/Smart Disc impact cue (user-confirmed working), R126 Medkit sound-handle fix (still needs audible user verification), original 10 Hz simulation, settings, controls, graphics assets, HUD/audio and save behavior.
- **Limits:** No retail user `AVP.jag` in this environment; no end-to-end campaign or real-window FPS tests, no original Jaguar hardware A/B. Tests show exact synthetic framebuffer equivalence, not a measured speed gain or total hardware pixel parity.
- **Distribution:** Current full source, both GCC and Clang Linux x86-64 executable Release binaries mode 0755, R133 notes and verification, updated comprehensive R1–R133 historical addendum; no older release ZIPs, commercial assets/ROM, saves, caches, private Ghidra databases or diagnostic patches. Maintain credits and licenses.


## R134 — Native HUD sample-column precomputation (RE #17, 20 October 2026)

- **Performance finding:** `overlay_hud()` copies a centre-sampled 320×228 representation of the host framebuffer before applying the Jaguar Object Processor HUD. Its R133 inner sampling loop recalculated the same X host coordinate for all 228 native Y rows, requiring 72,960 redundant X index divisions per HUD pass. For any given host width, the chosen source X is independent of Y and of all game state.
- **Precisely scoped change:** Add file-local `avp_gpu_hud_sample_native()` in `src/jaguar/avp_gpu/software_renderer.c`, replacing only the old native tile-copy loop. Its 320-entry stack array stores the existing `((2*x+1)*width)/(2*320)` X selection, including the original clamp. Y indices still use `((2*y+1)*height)/(2*228)` with the same clamp and the same source pixel. The code retains the native 320×228 HUD Object Processor composition, signed Jaguar state, transparency, nearest-neighbor full-resolution writeback and original 10 Hz game tick. No persistent cache or new mode exists. This reduces X divisions from 72,960 to 320 each HUD sampling pass; Y divisions remain 228.
- **Regression:** Added `tests/test_hud_sample_columns.c`, compiling the *actual production sample helper* and a verbatim R133 pixel-loop reference. Four distinct synthetic framebuffer contents times 26 resolutions, including 1×1, native size, ultrawide, portrait, and 3840×2160: **104 complete pixel-for-pixel native HUD-tile comparisons per compiler**, including buffer guards, PASS with strict GCC and Clang warnings-as-errors. This checks native tile sampling specifically, not entire retail hardware frame parity.
- **Full verification:** GCC complete regression runner PASS; Clang runner progressed through the R133 sprite comparison but reached the invocation limit, so the remaining registered Clang tests were rerun independently and PASS (combined sequential coverage complete). Strict GCC and Clang Release x86-64 Linux executables build PASS with four compiler jobs. Architecture-ownership and public-tree prohibited-commercial-content audits PASS. Clang's previously known `.avp_game_state` linker-section warning remains.
- **Diff scope:** Only the single host `software_renderer.c` production file changes. Test runner registration changes `tests/run_tests.sh` and adds the isolated regression. Original Jaguar game code, Alien cocooning/resurrection, enemy recoil and navigation/Queen restriction, Predator Medkit audio-loop fix, Smart Disc sound, save systems, user input and user settings are not altered.
- **Limits:** User's `AVP.jag` is unavailable in this sandbox; no ROM-backed game launch, full Alien or Predator campaign pass, audible live Medkit verification, hardware Jaguar A/B, or live high-resolution FPS benchmark occurred. Reduced arithmetic work is verified by source analysis, but measured wall-clock gain is **not** claimed. Predator Smart Disc impact audio is working based on user playtest; Medkit sound-loop fix still awaits user confirmation.
- **Release packaging:** Current complete source; current GCC and Clang Linux executables with POSIX executable mode 0755; R134 release notes, verification record and cumulative R1–R134 historical addendum. No older release ZIPs, commercial ROM/media/assets, saved games, generated caches, private decomp databases or instrumented builds. Existing credits/licensing remain intact.


## R135 — AAF sprite vertical inverse-sampling reuse (RE #17, 20 October 2026)

- **R134 baseline and opportunity:** `draw_amp_sprite()` already prepares each AAF source column's vertical spans and CRY colors once. Yet, every output X pixel belonging to that same column still retests `avp_gpu_sprite_sample_coord(yy, origin, scale)==top+syi` for all visible Y positions. That is mathematically identical for each destination X because the source row and camera projection are constant within the column.
- **One-module host-only change:** After the original projected `floor`/`ceil` spans and clipping, trim the first and last Y positions using the *same* nearest-neighbor pixel-centre sampler. For every strictly positive sprite scale, `floor((y+0.5-origin)/scale)` is monotonic in y; each source row's matching destination pixels are contiguous or absent. Cache the exact trimmed bounds in the existing per-column source-row entries and omit the repeated per-X Y check. Keep the original source-row order, color and transparency decisions, source-column X test, Z cutoff, window/door portal occlusion on each visible pixel, and frame painting semantics. No new persistent cache and no modification of original-derived cartridge gameplay or audio.
- **Differential proof:** The new `tests/test_sprite_row_sample_cache.c` retains an exact symbol-renamed copy of the **R134** production sprite function. Under GCC and Clang it verifies **672 full synthetic framebuffers per compiler** against R135 at original 320×228, 853×480, 1920×1080, and 3840×2160, covering multiple species, AAF frames/distances, reflected sprites, zero/CRY black pixels, vertical offsets, different scales, depth masks and missing/incompatible occlusion. An independent bound comparison checks **36,169 destination pixels per compiler** at heights 1–3840, scales 0.03–1024, clipped and fully offscreen source rows, and negative/positive Y offsets. All pixel outputs match.
- **Integration:** Strict GCC and Clang Release Linux x86-64 builds PASS with four build jobs. Full source regression coverage PASS under both compilers: monolithic GCC test runner reached the execution limit after the new sprite test; the remaining registered tests all passed separately. Clang ran the complete suite in two sequential segments. Architecture and prohibited-public-content audits PASS. The sole production change versus R134 is `src/jaguar/avp_gpu/software_renderer.c`; a new regression file and its `tests/run_tests.sh` registration complete the diff. No temporary diagnostics or normal-game instrumentation.
- **Unchanged:** Original 10 Hz simulation and all original-derived game logic; Alien cocoon/resurrection and save persistence; enemies, doors, Queen restriction and confirmed original recoil state rules; user-confirmed Predator Smart Disc impact sound; R126 Medkit audio-loop fix (still awaiting player audio check); HUD, terminal, controls, cheats, performance options, licensing and third-party credits.
- **Not verified:** Original `AVP.jag` was unavailable here, so no live original-ROM startup, full Alien/Predator campaign run, Jaguar hardware pixel A/B, real maximized-window FPS measurement, or audible Medkit healing test was performed. Source arithmetic savings and synthetic exact frame parity do **not** prove a measured FPS improvement or full Jaguar hardware fidelity.
- **Release:** Full current source, strict GCC and Clang Linux builds with POSIX 0755 executable bits, current release and verification notes, and cumulative R1–R135 historical addendum; a source-only alternative is provided. Do not bundle older ZIP releases, commercial ROM/media/resources, personal saves, build caches, Ghidra databases, or diagnostics.


## R136 — Exact retail 68000 BEQ correction for enemy pain snapshots (RE #17, 20 October 2026)

- **User-reported regression:** During a fully legitimate, cheat-free Predator campaign completion (ending `HONOR IS YOURS!`), the user confirmed that enemy pain reactions trigger repeatedly from one shot and appear to happen for every enemy, not only Marines. Marine facing direction also remains suspect but is a separate issue. Smart Disc impact audio is already user-confirmed working. The Predator Medkit loop fix remains pending direct in-game verification.
- **New original executable evidence overturns earlier conclusions:** The byte-exact retail runtime code representation `src/frozen_exact/RDB_TEXT_frozen_exact.s` begins at 68000 address `$8000`. At `$154CC` (`06 79 00 01 00 02 A6 A8`), the phase counter increments; `$154D4` masks it with 7. At `$15524`, `TST.W ($2A6A8).L` precedes `$1552A` `BEQ.W +$000A`, which SKIPS the health snapshot when phase == 0. At `$1552E` and `$15532`, the original 68000 copies `energy` offset `$26(A0)` to `oldenergy` offset `$28(A0)` on NONZERO phases 1–7. This is the opposite of the RE7 C reconstruction and the PC port, which used `if(entime==0)`. The runtime state thus held the same damage event stale across seven consecutive updates and re-entered the short recoil state repeatedly. These executable branch bytes are more authoritative than the prior reconstructed C and earlier review conclusions.
- **IMPORTANT HISTORICAL CORRECTION:** The R82, R121 and R123 assertions that the snapshot is refreshed only once every eight updates were **wrong**. The R82 removal of an unrelated instantaneous reset inside `amp_recoil()` was still correct: original recoil does not itself set `oldenergy`. But the original `UpdateAMPs()` snapshot runs seven of eight updates, not one of eight. R123's test of recoil on ticks 1, 4 and 7 reflected an *incorrect PC reconstruction*, not a valid original fidelity target. The new tests supersede those expectations.
- **Production fix:** In `src/game/amp.c` change exactly `if(entime==0)` to `if(entime!=0)` for `a->oldenergy=a->energy` before each active actor mode. Preserve original 8-phase counter, 2-tick knockback/recovery, pain audio selection, human tail stun/cocoon, species melee differences, and all original gameplay and host features. No guessed percentage, extra RNG, cooldown, diagnostic switch or audio workaround.
- **Tests:** `tests/test_enemy_recoil_fidelity.c` now exercises initial nonzero-phase injury consumption, the single valid phase-zero injury, automatic health catch-up on the very next tick, no repeated recoil on recovery, four ordinary species, and unchanged Alien vs Predator melee and Marine cocoon priority. `tests/test_amp.c`'s explanatory snapshot comment is corrected; its direct recoil semantics are unchanged. GCC and Clang strict focused runs PASS. Full suites, strict dual-compiler release builds, and public/architecture audits are detailed in R136_VERIFICATION.md.
- **Unchanged:** All Marine facing artwork (investigation still pending), rendering/optimizations through R135, Alien cocooning/resurrection and savegame persistence, Predator cloak/Medkit/Smart Disc, audio, controls, menus, Queen confinement, doors and geometry, original 10 Hz tick, developer cheats and settings. No original ASM or C reference archive modified.
- **Proof boundary:** Branch is confirmed against preserved byte-exact retail executable source words, not a fresh private `AVP.jag` runtime trace or Jaguar hardware capture. The canonical retail ROM was omitted from redistributable archives and is unavailable here. User in-game recoil and face-direction verification remains needed; do not equate static/runtime regression PASS to full hardware parity.
- **Packaging:** Current complete source; GCC and Clang executable Linux x86-64 builds with mode 0755; R136 release/verification notes and full R1–R136 cumulative historical addendum; source-only ZIP alternative. Exclude old release ZIPs, commercial ROM/media, saves, generated asset caches, private Ghidra databases and diagnostics, preserving credits and licensing.


## R137 — Restore Game cancellation button-release fix and frontend restoration scope (RE #17, 20 October 2026)

- **New user requirements:** Complete retail-authentic title screen text and behavior, species-specific styled Restore Game strings, menu transitions, new-game fade to black/heartbeat/portrait entry, character carousel/confirmation effects, actual loading simulation and fresh PRESS FIRE gate, complete campaign endings and High Score name-entry, vent-entry fade, functional developer warps around airlocks, and menu-specific keyboard/joystick bindings. Record these as outstanding; earlier source contains several partial implementations but they are not a fully reconstructed presentation. See `R137_FRONTEND_FIDELITY_WORKLIST.md` for precise original-derived entry points and remaining proof work.
- **Verified user campaign milestone:** Marine, Predator and Alien campaigns **all completed without cheats** in the native Linux port; Alien cocoons confirmed working in normal full playthrough. Screenshots supplied for Alien and Predator endings. This is gameplay completion, not hardware audiovisual identity.
- **R137 fix:** Backing out of title Restore Game emitted `SVXT` and reset Choice to zero while the user's CANCEL/FIRE could still be held. Its immediate next title scan could read that press as New Game and open the species portraits. Consume FIRE release via already-existing `Wait_Up()` after the cancel/redraw event and before returning to the title input loop. The change is restricted to `src/game/mjp.c::title_save_slot` plus `tests/test_mjp.c` held-C cancel/return-to-title/high-scores regression. No source-tree structural rewrite or new gameplay features.
- **Scope and certainty:** This is a requested input handoff repair. The archived readable-C reference lacks the added release wait; there is no fresh retail ROM trace of this particular menu branch in the working environment. Do not represent this as a newly proven original 68000 instruction. The exact retail menu output remains for the broader frontend audit. R136 source-proven recoil correction remains unchanged; Marine facing requires its own source audit.
- **Verification:** GCC/Clang targeted MJP regression PASS, both full regression suites PASS, and strict Release builds PASS. ROM-backed startup, complete live game, exact original Jaguar video/music comparisons and fresh user confirmation of the menu cancel fix are NOT performed. See R137_VERIFICATION.md.
- **Packaging:** Current complete source, strict GCC and Clang Linux x86-64 executables with 0755 permissions, R137 release and verification, cumulative historical addendum through R137, fidelity worklist; source-only alternative. No commercial ROM/media, prior release ZIPs, saves, generated asset caches, private decomp projects or diagnostics. Maintain licenses and credits.


## R138 — Combined frontend/title/credits/selection/name-entry, warp and Marine sprite-facing integration (RE #17, 21 October 2026 UTC)



- **Title/menu separation:** R137 presented the title artwork and menu choices simultaneously, placing brightly coloured menu text across the title logo. The frontend now presents the original title-art reveal phase and a distinct black-background main-menu surface. Title and Restore Game strings are bound to the existing Jaguar-derived text paths; occupied saves select a species-specific Fame font band from their `m`/`p`/`a` markers.
- **Idle attract versus CREDITS:** Explicit CREDITS is a separate title choice and invokes `AVP_MJP_CREDITS`, not the idle story attract (`AVP_MJP_INTRO`). The credited people are presented on a distinct paged screen with user controls, not a copy of the attract cutscene. The precise retail OP credits scrolling, spacing, and timings are not yet established; this credits display is a host-side reconstruction, NOT verified 1:1.
- **Character selection and gate:** The existing source-backed selection track tables and portrait event path remain in use. The final `End_Sele()` prompt now waits for the previously held Fire button to be released before accepting a new press; this prevents accidentally starting the game immediately with the character-selection press. Original loading simulation visual completeness remains outstanding.
- **High Scores:** Existing CPU/EEPROM score sorting and six-character editor now send the committed letters, active character and cursor to the frontend, enabling visible name entry without rewriting score rules. Host-generated names and original EEPROM behaviour remain available.
- **Developer level warp:** Page Up/Down stage changes now enter through the same `enter_retail_level` lifecycle as ordinary maze travel instead of a shortened door/saved-state initialization. Its centre/safe-spawn developer convenience remains. Reinitialization is code-level checked, not proof of every original airlock's in-game behaviour.
- **Frontend control bindings:** Adds saved `menu.key_up/down/left/right/accept/back` keysyms to `settings.cfg`, preserving default keys, existing Jaguar-like controller mapping, gamepad button choices, and existing gameplay bindings. New settings are configured in the settings file; a dedicated on-screen capture page for these six options is not implemented in this release.
- **Marine direction:** Original side sprite directions/reflections remain as in R137. The renderer's two longitudinal Marine walking views are exchanged so walking toward and away from the camera select the correct front/rear source ID. Static cardinal and flank selections have an isolated GCC/Clang regression. An actual Jaguar sprite/A-B and live scene check is still needed.
- **R137 cancellation behaviour** remains: closing RESTORE GAME does not activate SELECT CHARACTER via the previous held button.

## NOT yet certified/completed — do not mistake these for R138 fixes

The original Jaguar title text colour/pixel format (including the reported green/yellow corruption), exact title and cinematics fade pacing, fully faithful attract text/image compositions and original scrolling CREDITS screen, original heartbeat cue timing and all character-portrait transitions, complete original pre-game loading simulation before PRESS FIRE, ending animations/transitions for each species, ventilation first-entry fades, full hardware sound balance (especially the quiet Predator musical vocals), exact original score typography, GUI menu key-binding capture, and airlock live gameplay confirmation remain open. Some source-derived animation/ending routines already exist, but they have NOT been proved fully presentation-equivalent. No guessed vocal gain, synthetic song, random recoil chance, sprite replacement, or arbitrary transition timings were introduced.

## Gameplay preservation

All three campaigns were personally completed by the user without cheats on Linux Mint; Alien cocooning was confirmed working. R136's retail-branch-corrected damage snapshots and R126 Medkit sound loop fix remain unchanged. Predator Smart Disc impact sound was user-confirmed working. Original 10 Hz simulation, Alien/Predator/Marine rules, saves, Quickstate, cheats, existing settings, original audio patches and Jaguar source references remain intact.

## Verification boundary

The new dedicated `tests/test_marine_run_facing.c` and existing frontend/MJP tests pass under strict GCC/Clang. Full GCC/Clang source regression runner: PASS; strict GCC/Clang Release build: PASS; source ownership and prohibited-asset audits: PASS. No canonical 4-MiB `AVP.jag` or authentic JERRY wave ROM in this workspace: retail startup, human interaction, visual side-by-side original-hardware verification, Predator music vocal level, and full new three-campaign playthrough were NOT independently rerun. The dual binaries are Linux x86-64, POSIX mode 0755.


**Quality gate:** GCC and Clang complete suites, both strict release executables, architecture and prohibited-public-content audits PASS. Source-backed partial implementations are not a substitute for retail live/hardware tests. Consult `R138_FRONTEND_AUDIO_FIDELITY_LEDGER.md` and `R138_VERIFICATION.md`.


## R139 — source-grounded font-cell and Show_Tex presentation repair (RE #17)

**Scope:** This is an honest targeted correction within the requested comprehensive Jaguar frontend restoration; **it is not completion of the full original-frontend fidelity assignment**. The exact Jaguar ROM, DSP wave ROM, and paired original frontend/audio playback are not available in this runtime. In particular the host-authored R138 credits sequence, complete title/attract/ending visual parity, loading simulation, vent first-entry fade and Predator vocal-level parity remain open.

- **FILES 234 font-cell geometry:** the decoded 320x96 16-bit sheet contains 32 source columns at **10 source pixels per cell**. R138 incorrectly used its 11-pixel *destination cursor advance* as the 11-pixel source stride and glyph width, reading adjacent glyphs. Fix only the GPU host glyph sampler's source X stride/width to 10; preserve the Jaguar-derived 11-pixel destination cursor advance, font band and CRY conversion. R139 tests left-edge source texels at the second cell to ensure this issue cannot return.
- **MJP per-character text positions:** original `src/game/mjp.c::Show_Tex` sends each glyph to `draw_text` with its own explicit CPU-owned X, including an `@` half-width advance of 3 pixels. R138 appended the characters into a string and later drew them at uniform 7-pixel advances, losing that distinction. Save each position in display-only Jaguar frontend state and render characters at their received coordinates. The 68000 parser and original text resources are unchanged.
- **Regression checks:** focused `test_frontend_renderer` passes with strict GCC and Clang; strict GCC and Clang Linux Release builds compile. The original monolithic full regression runner reached its execution limit after `test_marine_run_facing` while entering the computationally heavy `test_sprite_column_cache`. The earlier registered tests and the remaining tests after `test_sprite_column_cache` separately passed with GCC and Clang. Do **not** describe the skipped heavy test as freshly passed in this revision.
- **Game preservation:** no change to original CPU-derived gameplay code or Jaguar damage/AI/weapon/cocoon/save semantics. R136 recoil, R126 Medkit, R138 Marine-facing and airlock routes remain unchanged. Prior user completed all three campaigns without cheats; R139 did not rerun any campaign or an authentic retail ROM startup.
- **Pending original frontend:** restore and certify the actual Jaguar title artwork and menu state phases; original-font palette/color presentation; the attract story (page transitions, typing, positions, graphics), CREDITS sequence versus idle attract (R138's manually paged credits is not a source-proven original implementation), heartbeat/character-select transitions, pre-game loading sequence and PRESS FIRE timing, species endings and High Score entry, duct fade visibility, developer warp airlocks, on-screen bind capture, and Predator vocal/music mixing. Maintain original fidelity, not replacements. Source/audit reference: `R139_FRONTEND_FIDELITY_LEDGER.md`.
- **Packaging:** current source, two x86_64 Linux executable builds with mode 0755, current documentation and cumulative project addendum only; no earlier release ZIPs, private ROMs, copyrighted game resources, saves, or private build caches.


## R140 — Original title screen remains until Fire (RE #17, October 21 2026)

**Fidelity objective:** Recreate the 1994 Atari Jaguar's original title and frontend, not a newly designed substitute. All three species' campaigns have been completed by the user on Linux Mint without cheats. Preserve the already working Alien cocooning, Predator Medkit sound fix, original enemy health-snapshot correction, save system and software-renderer optimizations.

**Source and reference finding:** R139's `NewTitle()` ran a 141-VBL title-art animation and then automatically entered `MTEST(AVP_MJP_TITLE)` without an input gate. The original cartridge manual's Getting Started instruction says to press any Fire button to discontinue the title screen. The 141-VBL authored object animation remains intact; afterwards `title_wait_fire` polls the original active-low Jaguar A/B/C bits and continues to emit `TICK` presentation events once per waiting VBL, until one of the Fire bits is pressed. `Do_Title` already runs `Wait_Up` before its menu selector, preventing the consumed title button from instantly selecting New Game. This is a minimal correction in `src/game/main_game.c`; no source-derived campaign, physics, enemy, or music code changed.

**Verification:** Strict GCC and Clang x86-64 Linux Release builds passed. Dedicated C99 active-low input/VBL event test (`tests/test_title_fire_gate.c`) passed under both compilers, with a real no-input waiting interval and immediate Fire exit. `tests/test_frontend_renderer.c` now holds the original TITL splash past its 141-frame interval and confirms its renderer remains in title mode until explicit TMEN. Both full GCC and Clang `tests/run_tests.sh` regressions completed with exit code 0, including the computationally expensive sprite-column test. No ROM-backed runtime A/B is claimed; user gameplay verification of title screen remains requested.

**Remaining original fidelity work (open, not rebranded as fixed):** R138's manually paged CREDITS screen has no verified original Jaguar basis; R139 still uses it, and R140 does not change it. The exact retail credits presentation, idle attract scene layout/scales/transitions, original OP title visual timing apart from the Fire hold, species ending animations/high-score presentation, pregame loading simulation and PRESS FIRE presentation, first-entry duct fades, airlock behavior under level-warp shortcuts, configurable on-screen frontend bindings, live Marine sprite direction verification, and Predator music's relatively quiet vocal samples still require source/retail matching. Do not add synthetic fades, new music or arbitrary vocal gain; obtain original trace, names/layout and DSP wave-ROM references before changing these. Authentic cartridge ROM and hardware sound wave reference were unavailable in this runtime.

**Release:** Current complete R140 source, both GCC and Clang Linux builds (POSIX mode 0755), release notes, verification document and cumulative addendum. No old ZIPs, commercial ROM, ROM-derived art, private user data, or third-party font binaries. Keep original credits and licensing.


## R141 — Character-selection MJP sound-dispatch parity (RE #17, October 21 2026)

**Objective remains strict 1:1 Atari Jaguar 1994 fidelity.** The three complete campaign playthroughs without cheats and verified Alien cocooning remain the last full user-tested milestones. No new gameplay rules, commercial assets, input changes, visuals, or arbitrary music gain were introduced.

**Confirmed source/backend mismatch:** Retail-derived `End_Sele()` in `src/game/mjp.c` emits event `SELS` (`$53454C53`) with authentic cartridge sound descriptor `$000221B8`, the 80-byte `TYP1B` FullSynth patch, immediately before the `SELT` text prompt. The R140 PC host in `src/platform/pc/pc_runtime.c::pc_front_event` forwards only `MJPA` ($4D4A5041) to the sound engine; `SELS` was dropped. The R141 PC host forwards both original frontend audio event codes with unchanged sound identity and right-side command. The MJP CPU event order and soundtrack master/mixer gains are unchanged. This restores the missing character-confirmation/typewriter cue. It is **not** a fix for quiet Predator vocals or character-select heartbeat music.

**Verification:** Strict GCC and Clang x86-64 Linux Release builds pass; targeted C99 MJP regressions pass with both compilers and verify the exact one-shot `SELS`/$221B8 event; the existing standalone FullSynth PCM regression passes under both compilers. Full `tests/run_tests.sh` attempted but did NOT complete within the execution limit: printed tests through Marine-facing and sprite-row sampling pass; expensive `test_sprite_column_cache` (or the subsequent floor raster tests when that stage is skipped) prevents a complete run in this environment. R140 had both complete suites pass, and those expensive renderer sources remain byte-for-byte unchanged in R141. Do **not** represent this as a new all-green suite result.

**Additional research findings, not implemented or certified:** RDB.DTA contains the authored title labels, multi-page idle intro text and selected original MJP screen strings, but no recovered full credits-page scripting. R138's host-written paged `Do_Credits` remains an invented substitute and cannot be called 1:1; the intro CPU `Do_Intro` original seven-page clock/skip path is preserved, but host pictorial composition, OP transitions, and story layout have not been verified against Jaguar. Original Jaguar/JERRY wave ROM and original 4MiB retail binary are not present in this runtime; Predator music gain must not be guessed. Remaining other frontend work listed in R140 ledger stays open.

**Package:** Current source with cumulative R1–R141 addendum, GCC/Clang Linux Release binaries executable mode `0755`, tests and current release notes; no previous release ZIPs, retail ROMs or proprietary assets. Retain all contributor attributions and licensing.


## R142 — Retail CREDITS return-path restoration (RE #17, October 21 2026)

**Authoritative distinction:** The original-derived `Do_Title` does not return a synthetic `Choice=5` to MAIN when the fourth menu item is selected. It emits its `CRED` presentation event, consumes button release, resets the selection and continues the same title selector. R138 introduced a new MAIN dispatch (`Choice==5`) and restarted the title menu after exiting its host-built credits pages. That CPU control-flow deviation is corrected in R142 while the backend credits screen remains explicitly **provisional / not 1:1**. The separate 800-VBL idle attract `Choice=4` branch is unchanged.

**Implementation:** In `src/game/mjp.c::Do_Title`, the original `CRED` event is restored as the selector-owned action. The existing PC credits pages are entered as an isolated display seam, with file 235 loaded only for that display, then file 208 rebound for the title menu after returning. The PC-only `CREX` event clears the presentation state without restarting `NewTitle` or resetting the Jaguar game state. `src/game/main_game.c` no longer accepts the synthetic `Choice==5` return. `src/jaguar/avp_gpu/frontend_renderer.c` recognizes the new cleanup event. R137 load-game cancellation and the independent idle attract path are preserved.

**Regression:** `tests/test_mjp.c` now holds Fire while entering CREDITS, uses C to exit, releases it and later presses Fire again on the original title menu. It verifies exactly one credit-open and credit-close pair, load-mode return from font file 235 to title file 208, no spurious transition to select character, and no `Choice=5`. Both GCC and Clang strict Release builds and the focused MJP regression pass.

**Important fidelity limits:** The displayed credits pages remain R138's host reconstruction, not the original Jaguar Object Processor credits animation. Intro picture sizes and positions, 1:1 credits visuals/timing, ending and High Score transitions, complete loading simulation, vent fades, Predator music-vocal mix, Marine-facing gameplay confirmation and developer-airlock live confirmation are **not** established by this change. R142 changes the CPU/menu return sequencing only, not game mechanics, scores, sound gains, or authored game data. All three campaigns were previously user-completed without cheats. The original Jaguar remains authoritative for subsequent reconstruction.

**Packaging:** Keep complete current source, cumulative project history, both GCC and Clang Linux executable builds with mode 0755, verification, current notes and existing third-party attribution. Exclude proprietary ROMs and extracted resources, old release archives, saves and build files.

## R143 — Configurable Jaguar frontend keyboard/joystick controls and exact attract-script regression (RE #18, October 21, 2026)

**Scope:** R143 is a limited PC host input usability correction plus source-backed CPU regression. This release does **not** assert reconstruction of retail Jaguar Object Processor graphics, the genuine CREDITS artwork/pages, load simulation, endings, name entry, vent fades, music balance, or native ROM-side A/B parity. Unfinished frontend tasks in R142 remain open.

**Input implementation:** `src/platform/pc/pc_video_x11.c` exposes the existing six frontend-only keyboard keys (Up/Down/Left/Right/Accept/Back) inside the on-screen F12 Options → Controls → Keyboard list. It also adds six optional separately rebinding joystick frontend actions in F12 Options → Controls → Gamepad, with button/axis-as-button capture and Backspace unbinding. `menu.button_*` configuration is read/written alongside existing `menu.key_*` settings. All six new joystick mappings default to unassigned (-1), allowing the previously working virtual Jaguar pad mappings to remain authoritative. The new bindings are used only while the retail-derived frontend requests input (`frontend_input`), not in campaign gameplay. Original 68000 input and native Jaguar C modules have **not** been edited.

**Attract CPU regression:** `tests/test_mjp.c` verifies all eight original RDB.DTA intro text pointers, all nine scene-index transition pairs, eight `One_Tick` calls per transition, and the 2,482 CPU-tick script for an empty text-rendering fixture. It is explicitly a CPU script check, not Jaguar OP framebuffer comparison. `tests/test_pc_frontend_bindings.c` now exercises the real host input settings/defaults, all six keyboard and gamepad option IDs, keyboard capture, gamepad button and axis-as-button capture, saved config and Backspace clearing without an X server, for GCC and Clang. The test is registered in `tests/run_tests.sh`. Retail entrance timeout remains 800 idle ticks.

**Research held back pending hard references:** Original object initialization fields are 192×144, initial Y=$0A/X=0, transition baseline Y=$12; these raw Jaguar OP registers cannot be copied directly as PC framebuffer positions without validating cropping, composition and all scene objects. R138 provisional host-credit pages are not evidenced to be the original Jaguar CREDITS and must not be treated as source-authored. The JERRY wave ROM is absent, so Predator vocal balance must not be guessed. See R143 retail frontend source audit.

**Verification boundary:** Strict GCC and Clang x86-64 Release builds succeed. Both full `tests/run_tests.sh` suites, including the new dedicated host input regression and expensive sprite-column comparisons, complete with exit 0 under GCC and Clang. Two test runners must run serially because they share `/tmp` executable names. A real original 4MiB Jaguar ROM, controller hardware interaction, retail OP movie A/B and audio DSP compare were not run, so on-hardware fidelity/visual results remain unverified. All earlier user-completed campaigns and Alien cocooning are retained unchanged.

**Packaging:** Updated complete source with full R1–R143 history, C and platform source/provenance/license files, current release notes and verification, dual x86-64 Linux GCC/Clang binaries mode 0755. No original ROM or proprietary extracted assets, prior release archives, save data, or cache objects.


## R144 — Retail SELECT OP portrait scanline extent (RE #18, October 21, 2026)

**Original data:** `src/game/mjp.c::select_authored_object` explicitly constructs each character-selection OP object with `Ob_Width=320` and `Ob_Height=239` before `Make_New` and `New_Make`; the 68000 phrase packer records the 239-line height. The original JPEG decoder supplies 320x240 picture data. The R143 PC renderer instead computed the scaled portrait height from all 240 decoded image rows, yielding a one-row excess at full and half scales.

**R144 host-only correction:** In `src/jaguar/avp_gpu/frontend_renderer.c::frontend_blit_select_object`, the vertical source extent is capped to the retail-authored 239 scanlines, and the destination height and row sampler use that same source extent. Small host-only synthetic images retain their actual height. No changes to original Jaguar CPU logic, OP object poses/scales, gameplay, sound, timing, or selection navigation. This repairs a verified geometry mismatch, not every aspect of OP sampling or compositing.

**Regression:** `tests/test_frontend_renderer.c` exercises the production `SELE` and `SOBJ` callbacks with a synthetic 320x240 portrait at 16/32 scale: 160 output columns by 119 rows, exact inclusive/exclusive edge pixels. Both GCC and Clang focused renderer regressions pass. Full compiler suites and native Release builds are tracked separately in the R144 verification report.

**Still open:** Full Jaguar hardware/software-frame comparisons for title, attract still placement, genuine CREDITS, eight-frame transitions, selection image ordering/precision, loading simulation, all endings, high-score editor visuals, vent fades, level-warp airlocks, and authentic Predator music/vocal balance. No claim of on-Jaguar A/B or campaign replay in this environment. Keep current full source, executable GCC/Clang Linux builds, R001–R144 addendum, release notes and credits; exclude older release ZIPs, retail ROM and proprietary resource assets.

## R145 — Restore automatic original title-to-menu handoff (RE #18, October 21, 2026)

**User-reported regression:** The completed title artwork persisted indefinitely rather than showing SELECT CHARACTER, RESTORE GAME, HIGH SCORES and CREDITS. The user correctly identified that the options appear after the title presentation ends, with no Fire press required. The R140 source added an unjustified active-low `title_wait_fire()` loop after the 141-VBL sequence, based on an overly broad reading of the Jaguar manual. This was a behavioral regression present in R140–R144; R140's interpretation is explicitly retracted here. The last pre-regression R139 `NewTitle()` reconstruction directly entered the MJP menu after the authored delay.

**Targeted correction:** Remove only the R140-invented wait loop and its call in `src/game/main_game.c`. Preserve `avp_mjp_prepare_title`, `Title()` (TITL event), the original 141-VBL `VSync` + `TICK` timing, menu `MTEST(AVP_MJP_TITLE)`, `Do_Title()` `TMEN` event, all control mappings, music, saves and original gameplay. The MJP frontend renderer already switches from title art to options on `TMEN`; no new synthetic frontend delays, new input translations, or image changes are needed.

**Regression replacement:** Remove `tests/test_title_fire_gate.c`, the incorrect test that enforced R140's invented behavior; replace with `tests/test_title_automatic_menu.c`, executing production `NewTitle()` with no Fire input to prove automatic transition after exactly 141 vertical blanks into the menu and character select. Expand `tests/test_mjp.c` to check that `Do_Title()` emits `TMEN`. Adjust the renderer test comment to acknowledge the CPU-directed automatic menu entry. Original history is preserved; incorrect R140 claims are not silently retroactively rewritten. GCC, Clang, public-tree and architecture verification are reported in R145_VERIFICATION.md.

**Fidelity and scope:** This is a source-backed removal of a new PC-port regression, not a change to genuine original-Jaguar code. The original C-decomp MAIN/NewTitle reconstruction predating R140 had no input gate. Other frontend picture parity and Predator audio issues remain outstanding. No retail ROM/hardware visual A/B or live playtest was available. R145 full ZIP retains only current source, two Linux executable builds, attribution/license, notes and cumulative addendum; no previous release ZIPs or retail assets.


## R146 — Original retail video-backed title/menu presentation correction (RE #18, October 21, 2026)

# R146 — Jaguar Title Artwork, Legal Notice and Menu Composition (RE #18, October 21, 2026)

## Original retail video used for this pass

The user supplied `2026-10-21 15-23-31.mp4`, a 100.965-second, 60-fps reference from the original Jaguar game in BigPEmu, plus original/PC screenshots. The first several seconds were skipped as requested. The entire clip was reviewed through its final return to the menu.

- ~6–10 s: the independent ALIEN and PREDATOR logo graphics animate into their settled title positions.
- ~10–13.6 s: completed title art shows the original three-line legal/copyright notice centered in the lower region.
- ~13.6–14 s: background artwork quickly darkens but remains visible, and the four menu entries and selection arrow appear on top in neutral white. Contrary to R138/R145 commentary, the retail menu **does not** occupy a black background.
- ~14–28 s: the menu remains live and unpressed. After the original 800 idle ticks it dispatches the intro automatically.
- ~30–90 s: the complete original story/attract page sequence runs with the original still artwork and typewriter-like text; after completion the title presentation restarts and automatically opens the menu again (~92–101 s).

Reference recording frame timestamps are approximate real-time media timestamps, not authoritative CPU VBL counts. Exact hardware OP scanline/fade values have not been recovered solely from video frames. Nothing from the recording is embedded as a copyrighted image asset.

## Direct R145 discrepancy and repair

The R138 title/menu split forced `frontend_renderer.c` to clear to black during `TMEN`. R145 successfully repaired the extra Fire wait but retained that *incorrect* background replacement. Its `authored_fame_text` rendered menu choices with the coloured Fame CRY glyph treatment that produced broken-looking multicoloured letters in the user's PC capture. R145 did not render the original visible legal text at all.

R146 confines the presentation correction to the hosted Jaguar frontend renderer and PC asset-loading seam, without touching original gameplay or `NewTitle`/`Do_Title` CPU logic:

1. The menu now continues drawing the **same settled FILES 208 background plus independent 205/207 logo sprites** and dims that completed composite using the Jaguar RGB16 fraction helper; it no longer discards the title artwork.
2. `TMEN` begins a host presentation-only brief fade (16/16 to 6/16 over 10 VBL `TICK` events), showing the menu text only after darkening. The 141-VBL CPU-owned title interval remains unchanged.
3. Main title-menu strings use the source-authored leading band marker, 10px FILES 234 font cells, 11px text advance, and existing CPU-provided menu selections/locations, but the **menu-specific** ink comes from the brush intensity as neutral white, matching the retail visual reference. Per-species score and occupied save-font rendering remain separately unchanged.
4. The final portion of the title splash now presents the video's three-line copyright notice using **small glyph brush pixels loaded from FILES 235 in the user's own retail ROM**. This supplemental title-only PC resource load does not alter the 9-entry original MJP title resource schedule. `©` and `™` currently use legible ASCII `(C)`/`(TM)` rather than asserting an exact Jaguar bitmap. The exact original legal glyph raster, typeface positions and reference timing remain to be reconstructed.
5. All original gameplay, menu 800-tick timeout, save-slot input, CREDITS return, attract text/page sequencing, character selection, and control binding paths are left untouched.

## Verification boundary

- Strict GCC and Clang Linux Release builds, full regression suites and static architecture/public audits are tracked in `R146_VERIFICATION.md`.
- The renderer regression explicitly fails the old black-plane behavior: it verifies that the very same background pixel persists at `TMEN`, dims over 10 CPU `TICK` updates, and leaves the title selection glyph neutral.
- The work is **not** represented as a byte-exact Jaguar Object Processor compositor or a full retail-ROM GUI playtest. The title animation total duration, legal ©/™ mark styling, fine-grained original fade curve, and other frontend effects remain open for exact original-source reconstruction.
- Bundles contain no retail ROM, extracted proprietary art, user save data, or prior ZIP releases. Executables remain separate GCC and Clang x86-64 Linux builds, with executable permission bits preserved.


## R146 follow-up — title transition frame ordering and pending retail footage

The original 100.965-second video at approximately 13.6 s shows title art darkening while the menu options are still absent; at approximately 13.8 s the four neutral-white choices are visible. The title-renderer now waits for its short 16→6 phase fade to finish before painting the choices. User navigation during the purely visual handoff remains immediately responsive. Source-backed inspection of CREDITS, HIGH SCORES, RESTORE GAME, and SELECT confirms their C-side control contracts, but the two additional videos mentioned in the follow-up were not accessible, so their visual fidelity is unverified. See `R146_FOLLOWUP_FRONTEND_SOURCE_AUDIT.md`.


## R147 — Video-based Credits scroll and Restore composition

# R147 — Video-referenced scrolling Credits and Restore slots (RE #18, October 21, 2026)

## Retail visual references

Three user-provided BigPEmu recordings are used as a reference, NOT shipped inside this release:

- `2026-10-21 15-23-31.mp4` — original title/legal/menu fade and attract loop.
- `2026-10-21 15-32-16.mp4` — Credits (~17–43s), High Scores (~46–50s), Restore Game (~58–62s).
- `2026-10-21 15-37-18.mp4` — Select Character carousel (~13–27s), Colonial Marine briefing, simulation loading, PRESS FIRE (~28–42s), then a cheat-altered gameplay startup.

The initial blank/irrelevant frames in the recordings are excluded as requested. Video times refer to capture timestamps, not decoded Jaguar VBL addresses.

## Changes since R146

1. Replaced the old *host-authored, manually paged* `Do_Credits()` (11 lines per page with A for next) with the observed automatic vertically scrolling credits presentation. The replacement's scroll starts from the bottom of the picture and exits at completion, and can also be dismissed with A/B/C. The fourth title option still enters and exits *inside* the existing modal title selector, without restarting the title animation or loading a campaign.
2. The Credits framebuffer now draws the existing retail FILES 208 backdrop and independent FILES 205/207 logo sprites in their settled title positions, then uses the same packed Jaguar RGB16 dimming arithmetic as the menu (6/16), instead of clearing to black. Credits scroll vertically on top; the names/role groupings were transcribed from the user's retail recording. It is not a generic 'Produced by' page anymore. No screenshot or other original-game pixel data are embedded.
3. Credits glyph coverage comes from FILES 235, decoded from the user's own cartridge at runtime, with the neutral-white text seen in the capture. Both scroll position and fade run on the original VBlank callback, not the host's arbitrary redraw rate.
4. Restore Game no longer prints `RESTORE GAME 2/3` behind `[ NO GAME ]` for empty save slots. Each empty slot is a single bracketed label; occupied slots retain their original m/p/a band and the CPU-owned negative slot encoding. CANCEL and navigation are unchanged.
5. New targeted GCC/Clang tests verify scrolling activation, VBlank progression, early exit, no-input automatic end, title artwork behind the scroll, removal of the former paginated credits event, and cleanup on return.

## Preservation

The established MAIN/MJP menu choices, title's original 141-VBL startup and 800-VBL attract timeout, save-slot data and encoding, character selection pose tables/controls, campaign logic, marine starting unarmed, high-score EEPROM logic, audio, multiplayer AI, and weapon damage remain unchanged. The only Jaguar game C changed is the explicitly provisional hosted Credits placeholder in `src/game/mjp.c`; no authentic decoded 68000-derived gameplay implementation has been rewritten.

## Known limitations and next work

- The footage establishes upward scrolling, text grouping, background, return flow, and approximate visible speed, but **does not establish exact original Object Processor glyph pixels or authoritative CPU tick constants**. R147's 1600-VBL total and 5/6-pixel-per-VBL movement are reference-video approximations, not verified decoded Jaguar constants. Preserve them as provisional and replace only with source-proven values.
- Copyright/trademark mark styling, credits' full glyph font shape/line breaks, perfect timing, High Scores composition/entry, and the character-selection/briefing fade remain in the fidelity worklist. The credit names have been transcribed from a video rather than extracted from original executable text resources.
- The Marine shotgun shown in the user's second video was enabled via a BigPEmu cheat. **Normal Marine starts unarmed and Security remains game-owned**; the footage must not be used as evidence to add a starting shotgun.
- A real retail-ROM Linux GUI side-by-side frame/animation test has not been performed in this environment. Compiling and synthetic framebuffer regressions cannot prove complete 1:1 Object Processor parity.
- Prior failed fix history (including the extra R140 Fire gate, R138 black menu, R145 colored glyphs) remains in the cumulative addendum. This package includes no retail ROM, extracted media, obsolete builds, or earlier release ZIPs.


# R147 video-to-source frontend fidelity ledger

| Reference interval | Retail behavior observed | R147 state |
| --- | --- | --- |
| `15-23-31` ~10–14s | Completed logo + legal image, brief hold, backdrop darkens before menu text. | R146 renderer retained; no additional title changes. |
| `15-32-16` ~17–43s | Credits travel upward continuously over settled dark title backdrop; text is light; returns to title menu. | Replaced provisional page selector with automatic scroll over same title sprites. Approximate motion/font remains. |
| `15-32-16` ~46–50s | High Scores has engraved grayscale Alien artwork, five ranked species-colored names/scores, `Press FIRE`. | Existing source-owned Fame score logic retained; full visual parity not yet measured. |
| `15-32-16` ~59–62s | Restore on dimmed title; occupied slot appears in styled text, unavailable slots show `[ NO GAME ]`, CANCEL below. | Fixed empty-slot text composition; existing slot selection preserved. |
| `15-37-18` ~10–14s | Black interstitial after Select Character, followed by framed carousel. | Current original-derived selection tables preserved; exact black-transition timing unverified. |
| `15-37-18` ~14–27s | Framed Alien, Marine, Predator carousel rotates in moving depth layers. | Existing `select_track` + `SOBJ` renderer preserved; no speculative pose changes. |
| `15-37-18` ~28–42s | Selected portrait expands to briefing. Text typed progressively; loading simulation followed by PRESS FIRE gate. | Existing CPU timing and separate MJP presentation phases unchanged; requires graphical follow-up. |
| `15-37-18` ~43s | Marine gameplay with cheat-provided shotgun. | Not a startup behavior; keep `cur_weps=0` from authentic source. |

No copyrighted original reference video frames are bundled. Role/name transcription and approximate scrolling geometry are visible-video observations, not ROM-proven implementation details.


---

## R148 — High Scores video-based renderer correction (October 21, 2026)

Continues the source and behavior confirmed in R001–R147; no earlier decisions or caveats are removed.

**Problem:** The High Scores scoreboard used five cramped small-spacing rows with no rank numbers and with misplaced score fields. The original `Do_Fame` calls `mjp_text_id($2A925)` after all five rows, but the PC GPU renderer appended the prompt's one-character text callback into `frontend_text[0]` instead of displaying it below the table. This conflated the score and typewriter display planes.

**Fix:** Renderer-only separation of the RDB `$2A925` prompt from Fame rows; video-based 24-pixel row spacing, rank column, separate name and right-aligned score columns, green small-font prompt at the bottom, name-editor cursor location adjusted consistently. The original CPU callback stream, EEPROM format, source-default scores, player-type scores and name editing algorithm are identical to R147. Regressions now check those GPU presentation boundaries.

**Source:** `src/jaguar/avp_gpu/frontend_renderer.c`; `include/jaguar/avp_gpu/state.h`; tests `tests/test_frontend_renderer.c`. No `src/game/` file changed.

**Important limits:** Target coordinates/shade are measured from the user-provided BigPEmu video and *not* hardware-register exact. No retail ROM or reference frame assets bundled. Still pending: OP-accurate glyph/raster/timing, High Scores name entry live GUI comparison, original character-selection animated fade and full simulation screen/video-verified transitions. The Marine starts unarmed, despite BigPEmu's weapon cheat in the character-selection recording.

See R148 release notes and R148 video fidelity ledger for details.


---

# R149 — Character-select visual/music reconstruction (21 October 2026)

# R149 — Character Selection briefing and title-to-selection music (RE #18, 21 October 2026)

## Changes

- The selected-species briefing now renders progressively using `TICK` events from the original MJP's `One_Tick` cadence. It is anchored to a common left margin rather than centring each line; the lower `LOADING SIMULATION...` string remains in place when `PRESS FIRE` arrives. A separate prompt buffer prevents SELT from replacing SELP content. This is strictly hosted Jaguar framebuffer rendering; the MJP input gate, species selection, and gameplay remain unchanged.
- The transition from SELECT CHARACTER on the title menu now fades the entire title/menu composition to black **and fades out title music**, then maintains the black transition until the first SELECT portraits. When the MJP `SELE` event begins the selection presentation, audio starts the retail FullSynth **character-select** descriptor `$2046C`, not the title theme descriptor `$20918`. It is loaded from the user's own verified retail `AVP.jag` by the existing synthesizer.
- Host title-to-SELECT fade is currently 40 frames at 60 Hz followed by 188 black frames. These values are **approximate, derived from the BigPEmu user video**, not proved CPU/OP constants. The reference image fades to black around 10.5 seconds and the portraits first appear around 13.8 seconds in the 15-37-18 video. No external music samples, royalty assets, or user video frames are redistributed.
- During the transition the X11 input/window event pump remains serviced. Fade graphics use existing Jaguar RGB16 packed fraction arithmetic. The synthesizer's current-music state is updated through `StartMus` when SELECT enters and cleaned up by normal game flow.

## Preservation

- `src/game/main_game.c`, `src/game/mjp.c`, all source-derived gameplay logic, level/AI code, Marine starting equipment, saves, scores, pause behavior, and the completed R146–R148 title/Credits/High Scores fixes remain **byte-for-byte unchanged**.
- Both GCC and Clang executable builds, complete source, full cumulative addendum and release notes are distributed. Linux binaries retain execute bits.

## Verification boundaries

Strict GCC and Clang Release builds succeeded, the focused SELECT framebuffer tests and music-state tests passed with **both** compilers, and both architecture/public-asset audits passed. The full GCC `run_tests.sh` run advanced through game and most renderer tests but exceeded the command's execution window; a final full-suite pass has **not** been established for this exact revision. Full Clang suite not run in this final revision. A live GUI video/audio comparison with the user's actual retail ROM is still required to certify precise screen/audio sync, original CPU blackout duration, FullSynth timbre and the complete loading animation. Exact portrait/sprite transitions, high-score typography, and Jaguar credits raster still have open fidelity work.

# R149 video/audio fidelity ledger

Reference: `2026-10-21 15-37-18.mp4` recorded from BigPEmu, approximately 60 frames/second. Approximate observed path: title with menu around 9.5–9.8 s; artwork darkens to all black by about 10.5 s; black holds until approximately 13.8 s; framed Alien selection then becomes visible; left/right scrolls through Alien, Colonial Marine and Predator; the selected Marine expands into its briefing; green progressive text, LOADING SIMULATION, later PRESS FIRE with a fresh input gate; eventual gameplay. Shotgun shown at startup is **BigPEmu's weapon cheat**, not normal Marine equipment (security 99 is not normal initial-state behavior).

Confirmed from local code: R148 did not select a new song at MJP `SELE` and the title score could continue. The retail Jaguar FullSynth character-selection descriptor at RDB address `$2046C` differs from title `$20918`. R149 now switches at `SELE` and applies the PC-only video measured fade at the title/SELECT resource boundary. Exact transitions/ticks are approximations, not original 68000 or Object Processor reconstructions.

Remaining: compare actual outgoing music envelope against emulator audio at 60Hz; verify fade frame, first audible character-select music sample and first portrait pixel on real synchronized reference; improve original framed-card carousel fidelity; reproduce exact CPU text/glyph timing and final loading simulation visuals without disturbing Fire gate; honor all previously completed campaigns and original enemy/weapon behaviors. No ROM data, audio clips or screenshots are bundled.


---

# R150 — Atomic character-selection OP presentation (21 October 2026)

# R150 — Atomic character-selection portrait presentation (RE #18, 21 October 2026)

## Correction

The recovered MJP function `select_emit_objects()` publishes all three Object Processor carousel phrases in the fixed sequence `SOBJ` slot 0, slot 2, then slot 4. In R149, the hosted PC `pc_front_event()` immediately repainted after **every** SOBJ, exposing intermediate lists that the original completed OP pass would not display. On initial entry, the SELECT renderer could also fall through to its full-screen decoded-portrait fallback before any authored pose was received. This conflicted with the recorded black-to-three-card reveal and could display intermediate, inconsistent portrait layouts during movement.

R150 continues forwarding all SOBJ state updates, but the PC front-end now presents the carousel **only after slot 4**, the completion of each three-object batch. The renderer withholds the select image and instruction overlay until the complete initial three-object pose has been received. While the original MJP selector is constructing its first OP list, the screen therefore remains black, instead of showing a full-screen portrait, partial carousel, or floating instructions. After list completion, existing carousel coordinates, depths, image assets, palette, and animation are used unchanged.

## Exact source scope

Production source edits are limited to `src/platform/pc/pc_runtime.c` (defer repaint until final SOBJ), and `src/jaguar/avp_gpu/frontend_renderer.c` (render complete carousel lists only; defer initial instructions). Added corresponding `tests/test_frontend_renderer.c` regression cases. All game-owned source under `src/game/` remains unchanged, including `mjp.c` and `main_game.c`. The retail music handoff (`$20918` title to `$2046C` character selection), fade/black interval, selection controls, selection expansion, progressive briefing, loading simulation, PRESS FIRE release/press gate, Marine unarmed start, AI, EEPROM and all three campaigns are preserved.

## Verification and limitations

The synthetic framebuffer regression verifies a blank SELECT frame before SOBJ, after only slot 0, after slots 0+2, and all three frames after slot 4. It also retains the 239-pixel Object Processor portrait-height scaling regression. Strict GCC and Clang builds and the architecture/public-asset audits were checked; see R150_VERIFICATION.md for completed regression status.

This is a source-backed **publication-order correction**; it does **not** establish pixel-identical Jaguar GPU raster output, hardware-accurate carousel compositing, or exact music-to-first-portrait synchronization. The earlier video-measured approximate transition duration remains an explicit R149 limitation, not newly proven by this change. No user ROM, emulator footage, proprietary image, audio or older ZIP is redistributed.

# R150 — Character-selection publication fidelity ledger

Original source: `src/game/mjp.c` `select_emit_objects()` emits SOBJ slots 0, 2, 4 consecutively; `select_pose()` and `select_expand()` call it for every completed OP update. R149's PC runtime sent a present command after each received event. Original visual reference: `2026-10-21 15-37-18.mp4` (BigPEmu). The recording shows a completed black title-to-SELECT transition followed by the three framed character portraits, then smooth left/right carousel movement; it does not show partial OP phrases or an unintended full-screen portrait before the carousel appears.

R150 implementation: do not present intermediate SOBJ updates, but preserve all SOBJ data events and commit after slot 4. In the renderer, make incomplete first-list data and instructions nonvisible until all three valid poses have arrived. This does not alter CPU selection phase, track arrays, displayed data/positions once committed, or how the species is chosen. Existing SELECT music and briefing improvements remain untouched.

**Unverified:** full live ROM/BigPEmu frame-by-frame comparison after compiling R150, exact Pixel/OP layering, timing with unmodified Jaguar hardware, and FullSynth tonal parity. These are not claimed complete.

---

# R151 — 21 October 2026

# R151 — SELECT zoom, audio entry synchronization, initial PC boot hold

## Source-backed portrait transition

The original MJP selector identifies the foreground species from its `select_track` data, hides the two background objects, then emits `SGCF` for the GPU's CROSS effect, advances its original 50-tick pause, emits `SGFI` for the fade, and finally enters the briefing. The R150 PC renderer ignored the selected portrait's existing OP scale and position during SGCF, crossfading two fully stretched images and making the selected card snap to a full-screen background.

R151 captures the selected foreground object's last valid SOBJ pose at SGCF (retail source image height 239); as the *existing 16-phase GPU CROSS* advances on original One_Tick events, the PC graphics backend grows the selected frame from those coordinates toward full-screen while cross-blending to the distinct species detail image. Gameplay-owned `src/game/mjp.c`, selection tables, sprite data, final species and timing are untouched. This is a source-guided presentation fix, **not** a byte-accurate disassembly of the GPU's scaling job. The exact hardware phase-to-scale relationship remains unverified.

## Character-selection music

The correct original score remains the retail FullSynth descriptor at RDB `$2046C` (the title uses `$20918`). R150 switched scores at `SELE`, during resource setup while the screen was still black. R151 queues that soundtrack switch and executes it when SOBJ slot 4 publishes the **first complete carousel list**. No musical data, patch parameters, sequencer timer, synthesis gain, or music/gameplay logic were changed. This corrects *sync*, not independently verified timbre. Without the retail cartridge and Jaguar JERRY waveform ROM, parity of the reconstructed synthesizer's timbre and sound balance cannot be claimed.

## Cold-start dark hold

The PC executable previously showed the title immediately after creating a window. R151 adds one initial **60 × 16.666667 ms** dark host interval when launching a ROM-backed campaign, before the first `NewTitle()` call. It does not repeat on post-game return to the menu, bypasses developer immediate mode, and leaves the CPU-owned 141-VBL original title presentation untouched. This host boot interval is **provisional**: the exact retail boot wait has *not* been verified against the ROM bytes (the commercial ROM is not in the accessible files), so do not describe it as a recovered original Jaguar constant.

## Regression scope and preserved behavior

- Production changes: PC entrypoint, PC runtime frontend event, Jaguar frontend presentation renderer and presentation state only.
- Original gameplay source tree (`src/game/`) remains byte-for-byte identical to R150 (all 33 source files).
- Focused framebuffer test now verifies the chosen 16/32-scale card initially occupies its CPU-reported position instead of appearing full-screen, and that it expands/crosses to the detail image using tick-driven phases.
- No original Jaguar ROM, image, soundtrack, waveform ROM, user footage, or previous release ZIP is bundled. Asset crediting and existing licenses are preserved.

# R151 — Fidelity ledger, title and SELECT

| Feature | Evidence and implementation | Unverified |
|---|---|---|
| Chosen portrait approaches viewer and switches background | BigPEmu reference `2026-10-21 15-37-18.mp4`; original MJP `SGCF`, `SGFI`, SOBJ, 50/20 tick pauses; hosted scale/cross | Exact GPU scaling curve, per-pixel and fade rates |
| Character-select theme entry | Cartridge descriptor `$2046C` referenced in reconstructed game; changed SELE -> first completed SOBJ list | Original sound timbre, exact onset and volume relative to BigPEmu; no retail cartridge/JERRY wave ROM available |
| Startup wait before title first appears | User-reported Jaguar cold-boot behavior; host-only 60-VBL black interval | Exact retail initial delay; no ROM-byte comparison made |

Original game source unchanged. The old R149 fade-to-SELECT black interval is still a **video-derived approximation** of 40/188 VBLs. No new guesses have been substituted for source-derived game rules. Fidelity claims are bounded by available evidence.


## R151 final correction and verification note

The provisional 30,40,260x178 missing-pose fallback in the first R151 work copy
was removed before packaging. When MJP supplies a full authored carousel pose,
SGCF follows that object; when a host-only immediate selection has no pose,
use the prior full-screen CROSS behavior instead of making up a position.
The portrait midpoint framebuffer check validates both card growth and picture
cross-blending in a fixed tick, independent of PC repaint frequency.
Both strict compiler builds and focused frame regressions pass. GCC and Clang
full regression logs reached their final success line before this last narrow
fallback change; the modified renderer was recompiled and retested with both
compilers afterward.

---

# R152 — 21 October 2026

# R152 — Original-footage SELECT portrait approach refinement

## Scoped implementation

The user-supplied BigPEmu recording `2026-10-21 15-37-18.mp4` shows the
selected Marine portrait becoming the sole visible card, growing from its
last carousel pose while its background transitions, over approximately
0.8 seconds. Between 27.0 and 27.8 seconds in the recorded sequence the
frame approaches full-screen and background imagery changes. This is
consistent with the 50 original MJP `Pause()` ticks following `SGCF`, but is
*not* proof of the Jaguar GPU's internal interpolation curve.

R151 completed the entire 16-phase renderer effect after only 16 VBLs
(approximately 0.27 seconds), leaving an unnecessary static period before
MJP's 50-tick interval ended. R152 now advances the selected object's size
and position on **each of those 50 existing game ticks**. The Jaguar RGB16
cross arithmetic and 16-step packed-color phase remain in place; the GPU
phase is distributed across the existing MJP interval. Multiple host
redraws within one Jaguar tick cannot progress the motion.

The R151 cross also revealed the destination background across the full
screen before the moving portrait reached those pixels. The reference keeps
uncovered areas black. R152 confines both source and destination image
samples to the expanding portrait's rectangle, retaining black outside it.
The selected object grows to the full-frame image; the subsequent `SGFI`
fade and original PRESS FIRE logic are unchanged.

## Source preservation

Only the hosted Jaguar frontend renderer, its GPU presentation state, and
its framebuffer regression are changed. Every original `src/game/` file is
byte-for-byte identical to R151. No ROM content, artwork, copyrighted sound,
JERRY wave data, or old release ZIPs are added to the package.

## Remaining fidelity gaps

The renderer is now closer to the recorded SELECT motion, but exact OP
fractional scaling, color blending, and inter-frame behavior still need a
live retail-ROM comparison. The startup dark hold is still a provisional
60-frame host interval rather than an exact recovered Jaguar boot timer.
The character-selection score uses the original `$2046C` FullSynth
cartridge descriptor, and it is cued at the first completed three-object
list; its authentic sound depends on correct JERRY synthesis. In the absence
of the optional, externally supplied authentic 4096-byte `jagwave.rom`, the
engine uses mathematical waveform approximations. The app already supports
`--wave-rom` or an authentic `jagwave.rom` alongside the executable. R152 does
not alter music pitch, patch bytes, score events or global gain without
source-backed evidence. No new audio parity claim is made.

# R152 — Video fidelity status

| Observation | R152 action | Status |
| --- | --- | --- |
| Marine portrait zoom takes roughly 0.8 s after selection | Distribute motion across existing 50 MJP ticks, not 16 | Framebuffer-verified, visual parity unverified |
| Background outside expanding portrait remains black | Clip cross-blended from/to samples to moving card | Framebuffer-verified |
| Distinct character-select music begins with portraits | R151 selection cue and retail `$2046C` preserved | Correct descriptor; exact timbre unverified |
| Executable initially waits before title | R151 host 60-frame dark hold unchanged | Original timing remains unverified |

The recording is a target, not a source of licensed game assets.


## R153 — Wave-ROM discoverability and boot window responsiveness

See `R153_RELEASE_NOTES.md`. R153 extends the two verified game-executable parent directories searched for the **already supported** authentic JERRY wave-ROM file; 4096-byte length and exact known SHA-1 remain required. The cold boot's 60-frame black host interval remains a clearly **provisional** visual emulation of the original startup but now presents a black framebuffer and processes window/input events each frame rather than locking up the UI thread for the entire hold. No Jaguar CPU/game code, score events, patch parameters or synthesized fallback wave values changed. The original cartridge ROM is never treated as hardware JERRY wave ROM. Video/audio parity remains open.

## R154 — Hardware-fidelity research and AVP.jag-only policy

R154 reverses the optional external JERRY wave-ROM discovery added earlier. No `jagwave.rom` or `--wave-rom` support remains in active code; eight mathematical waveform categories are synthesized deterministically in memory from internal formulas, while music and effects continue to use the original retail `AVP.jag` descriptors. This is an intentional scope simplification requested by the user, not a claim of hardware-identical timbre. The old releases and historical references remain documented as history only. Original CPU gameplay and MJP sources remain unchanged. The focused host-audio regression now tests built-in carrier wave diversity and deterministic reinitialization rather than accepting externally supplied 4 KiB binary wave images. See `R154_TOM_JERRY_HARDWARE_FIDELITY_AUDIT.md` for Atari hardware source links, precise TOM/JERRY mapping, unresolved DSP program branches, validation limits and next fidelity work. No copyrighted ROM contents or third-party emulator code were imported.

## R155 — TOM SCBITOBJ fractional scaling correction (October 21–22, 2026)

The retail Atari Jaguar's SCBITOBJ `HSCALE` and `VSCALE` are 3-bit-integer/5-bit-fraction object-processor fields: 32 is 1.0. With `REMAINDER=VSCALE`, hardware consumes source lines as it decrements its remainder by 32 each output scanline, adding VSCALE until positive and advancing the source line each time. For the select carousel, the mathematically equivalent source index at output pixel `n` is `floor(n*32/scale)`, and the number of output pixels from `source_count` pixels is `ceil(source_count*scale/32)` (subject to clipping).

The R154 host renderer instead sampled `floor(n*source_count/rounded_destination_count)` and generated output dimensions by flooring `source_count*scale/32`. Those calculations disagree for fractional scales and incorrectly drop the final partial scanline. R155 corrects the SELECT portrait OP host sampler and matches the stored start size of the zoom to the fixed-point output extent. The CPU-authored source height remains 239 (rather than the decoder's 240 available lines), so the unused final decoded row is still untouched. This is specifically the AVP SELECT display path, not a claim to implement a complete general-purpose Object Processor or to adjust the Jaguar game code.

Regression: synthetic 10×10 source at scale=21/32 produces exactly 7×7 output and selects source pixels by 32/21 fixed-point stepping; a real-size 320×239 portrait at scale=16/32 draws the final partial output row (120 rows total). R154's outdated 119-row test is corrected rather than left as an incompatible assumption. Original game code remains byte-identical. TOM scaling and JERRY audio still require final ROM-driven, side-by-side hardware validation.

Reference: Atari Jaguar Software Reference Manual (TOM Object Processor, SCBITOBJ: HSCALE/VSCALE/REMAINDER), indexed at https://asterick.github.io/jag-docs/tom/object-processor.html . The reference was used as a behavior specification. No original or third-party code or proprietary ROM data was imported.

The engine continues to use only user-provided `AVP.jag`. Hardware wave-ROM loading is not reinstated; character-selection music waveform exactness, DSP MAC/interpolation behavior and startup black delay remain open issues.

## R156 — JERRY stereo accumulation width (October 21–22, 2026)

The hosted `src/jaguar/host/fullsynth_host.c` previously summed stereo voice contributions into C `int` accumulators, casting each voice contribution to `int` before addition. This exposes the mixer to signed 32-bit overflow/undefined behavior for sufficiently large multi-voice sums, before final 16-bit DAC clamping. Atari's JERRY DSP provides an extended signed 40-bit multiply/accumulate path and signed output saturation; the host must at minimum avoid earlier 32-bit overflow. R156 widens both the music mixer accumulation interface and the shared music/effect final sum to `int64_t`, preserving original right shifts, pan weights, master volume, and final `[-32768,32767]` saturation. A separate synthetic 16-voice test checks both positive and negative clipping at final output. This test ships no retail audio and requires no hardware or secondary ROM.

**Scope boundary:** R156 does not implement the original DSP instruction sequence or its exact 40-bit accumulator wrap/saturate points. The internal oscillator tables, score stream, instrument patches, music tempo, note timing, stereo panning and envelope processing remain exactly as R155. Without the verified user's `AVP.jag` loaded and an apples-to-apples audio comparison, original Jaguar/BigPEmu timbre parity cannot be claimed. The original 33 `src/game/` files are unchanged. No older release ZIPs, copied emulator code, BIOS, game ROM or wave ROM are included.

Hardware references: Atari Software Reference Manual, JERRY DSP MAC/SAT16S/SAT32S, https://asterick.github.io/jag-docs/jerry/dsp.html and JERRY Audio System https://asterick.github.io/jag-docs/jerry/audio.html . These were used as specifications only.

## R157 — JERRY type-44 envelope arithmetic (October 21–22, 2026)

In the AVP.jag-only FullSynth host implementation, the compressed sample + envelope path (module type 44) previously computed `cur += slope` using signed 32-bit C values and also subtracted two signed values for an envelope sign check. Both operations can invoke C's undefined signed-overflow behavior. JERRY's DSP uses 32-bit registers with deterministic modulo-2^32 addition/subtraction before inspecting the resulting sign bits. R157 now performs the additions and subtraction in unsigned 32-bit arithmetic and explicitly interprets the wrapped sum as a signed 32-bit register value. The envelope's existing interpolation, note parameters, volume, pitch, sample selection, patch descriptors, loop/release decisions, pan, voice allocation and stereo mixing remain unchanged.

A new synthetic type-44 envelope test enters the signed-overflow boundary and checks audible output on successive samples. It passes with both GCC and Clang. GCC's `-fsanitize=signed-integer-overflow -fno-sanitize-recover` run detects the original R156 error at `fullsynth_host.c:387` (2147418112 + 131072) and passes R157. The fixture synthesizes all its data; it embeds no music, wave ROM or cartridge assets.

## Verification limits

This corrects one DSP-register arithmetic mismatch, not the complete JERRY program. FullSynth still uses mathematical approximations of the eight waveforms; the remaining five source-program indirect branches and the exact timbre are unverified. No other commercial ROM, hardware firmware or user-supplied wave file is needed. `AVP.jag` remains the only required ROM. Neither the CPU/game source, score, instrument parameters, audio clock, nor TOM presentation is changed.

References (behavioral specifications, not copied code): Atari Jaguar Software Reference, [DSP arithmetic](https://asterick.github.io/jag-docs/jerry/dsp.html) and [JERRY sound interface](https://asterick.github.io/jag-docs/jerry/audio.html).


## R158 — Signed JERRY fixed-point shifts

The behavioral FullSynth path is now explicit about sign-extending arithmetic right shifts for negative carrier/modulator, interpolation, compressed-sample and envelope intermediates, using defined C99 unsigned-magnitude arithmetic and a source-independent synthetic oracle. GCC and Clang signed shift semantics should yield the same PCM as previously; this is primarily portability and arithmetic fidelity work, **not** an achieved character-selection timbre repair. Original `src/game/` 33-file tree remains byte-identical to R157. Exact JERRY DSP reconstruction, wave tables, and ROM-vs-BigPEmu auditory matching remain pending. See `R158_RELEASE_NOTES.md` and `R158_JERRY_SIGNED_SHIFT_RESEARCH.md`.

## R159 — Previous-session Ghidra findings recovered, read-only analysis

R159 is research-only. No gameplay, synthesizer, sound selection, ROM loading,
frontend, build configuration, or other production implementation changed from
R158. All GCC/Clang Release executable outputs continue to represent the
identical R158 behavior. The R89–R93 original-code Ghidra handoff reports were
recovered from previous uploaded session files, identifying the exact
80-byte voice record stride, physical pan field 19 (after delayed `r15+4`),
three module handlers (types 4, 32, 44), first DSP jump at F1B0F6,
two further table-driven indirect branches and two memory-derived returns.
R91's true 1,085 executable instruction positions were distinguished from an
older 1,328 count that included embedded table bytes. Nine current host
source crosswalk assertions PASS. A new SHA-gated, read-only Ghidra script
was authored to verify the previously recovered table ranges on a privately
imported original DSP image. Ghidra 12.1.4 and the authenticated private DSP
image are not accessible in this environment; the new Ghidra script was NOT
run, and no new original-DSP dynamic branch claims are made.

R159 deliverables: `RESEARCH_R159/`, `R159_RELEASE_NOTES.md`, and
`R159_VERIFICATION.md`. The original 33 game-source files and the complete
runtime source are byte-for-byte identical to R158. `AVP.jag` remains the
only required ROM. No new game assets or hardware ROM are included. Next:
source-verified register-page/interrupt pipeline modeling and branch-return
trace, followed by instruction-by-instruction per-module comparison, not
speculative waveform or envelope changes.

## R160 — Original FullSynth common mix shift and master gain

R160 uses the publicly preserved original FullSynth DSP instruction words,
corroborated by earlier real Ghidra R89–R93 work, to identify a genuine
host-mixer translation discrepancy: the original per-voice pan products are
summed in r9/r26 without early right-shifts; the common mixer shifts these
**combined** channels at `F1B100/F1B102`, applies master gain at
`F1B10C/F1B10E`, and shifts again at `F1B110/F1B112`. R159 instead performed
each voice's `>>15` before addition, losing low-level samples when quiet
voices overlap. R160 changes only hosted FullSynth, deferring pan
normalization until after all music/FX contributions, and adds a synthetic
low-level two-note test that fails the old behavior and passes the new one.
Both strict Release compilers and GCC/Clang sanitizer regression pass.
The original 33 game-source files are byte-identical to R159. Current host
waveform approximations, pitch, score timing and per-voice data remain
unchanged; no secondary ROMs or proprietary assets are added. Full emulator
instruction / PCM parity is not yet established. See R160 research and
verification notes for test coverage, including the unfinished expensive
sprite comparison and independent Clang whole-suite status.

## R161 — Signed low-half stereo multipliers and register-width parity

Using the original FullSynth instruction words preserved in the user's public
Jaguar decompilation and RE #15 Ghidra findings, R161 corrects the host's
post-R160 stereo register arithmetic. R160 correctly summed raw voice pan
products before the channel shift, but treated r9/r26 as unrestricted 64-bit
channel totals and applied full-width master gain after the shift. Original
JERRY uses 32-bit GPR `ADD` wrapping, 32-bit `SHARQ`, and signed 16x16 `IMULT`
reading only the bottom halves of its operands, both for pan and master gain.
R161 uses `uint32_t` channel addition, portable two's-complement conversion,
explicit signed low-16 multiplication, and original shift order. The four synthetic
16-voice overflow cases fail R160 and pass R161; both GCC and Clang audio regression
and signed-overflow sanitizer runs are required. Original 33 gameplay files,
frontend, audio patches, sequencing, waveform approximations and controls are
unchanged. Only `AVP.jag` is needed; no commercial or hardware ROM is bundled.
Exact DAC clipping, FM interpolation, DSP interrupts and original output A/B
remain unverified. See R161 research and verification for bounded test claims.

## R162 — Source-proven FM wavetable 8-bit interpolation coefficients

The public frozen-exact original FullSynth DSP source and earlier RE #15 Ghidra analysis establish that its FM oscillator interpolate path subtracts the 8-bit phase fraction from `$ff`, not `$100`. The R161 host's `host_wave_sample()` incorrectly weighted the current wavetable sample by `256-fr`. R162 changes the weight to `255-fr` while retaining the 8-bit shift, so shared FM carrier and modulator oscillator samples follow the source-proven 16x16 multiply/accumulate math. Two synthetic sine-wave positions with fraction 0 and 255 fail under R161 and pass R162, without requiring or bundling audio assets. Gameplay 33/33 source files, patches, sample sources, event timing, screen rendering and all other audio synthesis remain unchanged; `AVP.jag` stays the only required ROM. Ghidra itself and user ROM/real PCM comparisons were not run for this exact revision. Refer to `R162_RELEASE_NOTES.md`, `R162_VERIFICATION.md`, and `R162_JERRY_FM_INTERPOLATION.md`.


## R163 — Original JERRY FM feedback signed-low-half arithmetic

The original 2,952-byte FullSynth DSP program and RE #15 Ghidra R93 field
mapping show that the FM synthesis handler performs signed low-half `IMULT`
at `$F1B376` (envelope/modulation depth vs physical word 16), `$F1B382`
(feedback index vs oscillator), and `$F1B37C` (gain path). R162's host code
used full-width 64-bit values for these operations, so upper 16 descriptor
bits could incorrectly affect generated feedback phase/volume. R163 uses
explicit low signed-16 conversion with original shift counts, without
changing score data, waveform shape, event timing, original game logic,
frontends or other modules. A 4-descriptor synthetic 64-frame PCM parity
fixture passes GCC and Clang, while the unchanged R162 mixer fails it.
No commercial samples or hardware ROMs are packaged, and `AVP.jag` remains
the sole runtime ROM. This is **not** a claim of cycle/sample-exact FullSynth
or BigPEmu parity. See `R163_RELEASE_NOTES.md` and the R163 research and
verification notes for bounded evidence.


## R164 — JERRY FM envelope interpolation signed-low-half MAC

The R89–R93 original DSP Ghidra investigations, publicly preserved exact
FullSynth instruction words, and Atari hardware semantics show that the FM
envelope table cells are loaded as 32-bit words but the paired `IMULTN` and
`IMACN` at `$F1B36A/$F1B36C` use only their signed 16-bit low halves. R163's
host envelope interpolator mistakenly used the entire signed 32-bit cell.
R164 converts those two operands through the already-tested, explicit signed
low-half helper, preserving the original 8-bit interpolation weights and
arithmetic shift. A synthetic 64-frame two-envelope fixture differs only
by high 16 bits and fails R163 but passes R164 under GCC/Clang; sanitizer and
complete-suite status are recorded separately in `R164_VERIFICATION.md`.
Original 33 gameplay-source files, music sequence and waveform approximations,
frontend visuals, save, and user options remain unchanged. `AVP.jag` is the
only needed ROM. No original sound/image asset, Ghidra private binary, or
proprietary hardware ROM is distributed. PCM parity to original Jaguar and
hardware waveform identity remain unverified.

## R165 — FM envelope CMP negative-flag fidelity

R165 examines the public frozen-exact original FullSynth DSP instructions and the preserved RE #15 R89–R93 Ghidra reconstruction. In the FM synthesis handler `$F1B332` executes `CMP r22,r24` and `$F1B336` conditionally branches on **N clear**; the DSP's effective envelope end decision therefore uses bit 31 of a wrapped 32-bit *end minus phase* result, not C's unsigned relational operator. R164 incorrectly implemented the end test as `ep > m->p[12]`. R165 replaces only that decision with `((m->p[12] - ep) & 0x80000000u) != 0`. The existing loop/end branches and all original game code are unchanged. New synthetic descriptor fixtures demonstrate both normal and wrapped cases; the original R164 host fails a fixture that R165 passes under GCC/Clang. Actual retail audible impact is not established, and the port's mathematically approximated hardware waveforms remain the principal known tonal limitation. R165 retains `AVP.jag` as the sole required game ROM, distributes no copyrighted ROM or hardware wave data, and retains both GCC/Clang Linux executable builds. Verification is recorded in `R165_VERIFICATION.md` and source instruction evidence in `docs/R165_JERRY_FM_ENVELOPE_CMP_NEGATIVE_FLAG.md`.

## R166 — JERRY compressed-sample CMP negative-flag fidelity

R166 applies the same verified Jaguar DSP CMP negative-flag rule from R165's FM envelope to the original compressed-sample handlers for modules 32 and 44. The original program executes `CMP r5,r3` at `$F1B27C` and `$F1B3A4`, then branches at `$F1B280` and `$F1B3A8` when the wrapped 32-bit subtraction's negative flag is clear. R165 incorrectly tested unsigned `pos > end`. R166 uses bit 31 of `(end - pos) & 0xffffffff` while retaining sample bounds, loop/release and all descriptor behavior. Generated two-byte audio fixtures distinguish the old and new branch paths, including an out-of-bounds synthetic wrap state. This proves branch semantics only; actual retail audio changes are unverified. No original game source, external ROMs, waveform approximations, music scores, or graphics were modified. `AVP.jag` remains the only required ROM; both GCC and Clang executable builds, complete source and cumulative historical addendum are retained. Refer to `R166_VERIFICATION.md` and `docs/R166_JERRY_COMPRESSED_CMP_NEGATIVE_FLAG.md`.


## R167 — JERRY FullSynth 40-bit MAC / RESMAC register-width fidelity

Original recovered FullSynth DSP instruction chains at `$F1B36A/$F1B36C/$F1B36E/$F1B372` and `$F1B494/$F1B496/$F1B498/$F1B49A` prove that 40-bit MAC results are returned to a 32-bit DSP register by `RESMAC` **before** the arithmetic right shift. R166's 64-bit host sum skipped that 32-bit transfer boundary. R167 adds a defined signed-low-32 register conversion and applies it in both corresponding FM interpolation paths, preserving correct signed low-16 operands and the original 255-based weights. Synthesized boundary tests cover the non-equivalent overflow case with GCC/Clang and UBSan. Normal 8-bit weights do not reach that boundary, so actual audio changes are not claimed. The standard GCC and Clang suites both received complete coverage in unchanged execution groups after the GCC monolithic command exceeded its time limit. Original 33 game source files, existing effects/music waveforms, presentation, save behavior, all options, and credits remain unchanged. Ghidra was not newly executed. Full Jaguar audio parity remains open. Only `AVP.jag` is required; no copyrighted proprietary asset is added. See `docs/R167_JERRY_MAC_RESMAC_REGISTER_WIDTH.md` and `R167_VERIFICATION.md`.


## R168 — JERRY compressed-envelope signed-low-half multiplication

Original DSP type-44 handler `$F1B442/$F1B444` and `$F1B446/$F1B448` executes two signed 16×16 `IMULT` instructions separated by arithmetic right shifts. R167 performed the first envelope multiply using the full host 32-bit shifted envelope register, incorrectly exposing upper 16 bits. R168 uses exact signed-low-16 operands for both multiplications and the plain compressed handler's volume stage. A synthetic pair of envelope states `0x20000000` and `0xA0000000` has the same signed low 16 bits after the first shift; R167's audio differs, R168's 64-frame stereo output is identical and nonzero under GCC and Clang. The older R157 overflow test was corrected because its previous negative PCM expectation came from the now-removed full-width multiplier; the wrap and undefined-behavior checks remain. Complete GCC/Clang Release builds, regression suites, sanitizer checks, architecture/public-asset audits and ZIP-integrity validation pass. No change to the 33 original game-source files or to waveforms, authored instruments, music timing, UI, save, or gameplay semantics. Earlier Ghidra R89–R93 notes are retained, not rerun. Exact BigPEmu music equivalence and interrupt/wavetable behavior remain unverified. The only required game ROM is `AVP.jag`, with no new copyrighted assets. See `docs/R168_JERRY_COMPRESSED_ENVELOPE_IMULT_WIDTH.md` and `R168_VERIFICATION.md`.


## R169 — JERRY FM envelope-before-oscillator volume multiplication

Using the original FullSynth DSP assembly and prior real Ghidra R89–R93 crosswalk, R169 corrected the type-4 FM output path's instruction order: `$F1B374` multiplies interpolated envelope by signed-low-16 volume, `$F1B378` shifts that register, `$F1B37C` multiplies by the oscillator, `$F1B38A` shifts again. R168 reversed the first two multiplications, changing rounding. The new generated sine/envelope PCM regression produces left=0/right=3794 from R169 and fails in R168; GCC and Clang, sanitizer builds and both full regression suites pass. All 33 original gameplay files are byte-identical. The separate FM feedback path and remaining synthesized waveforms, authored music data, UI, saves, controls, and gameplay remain unchanged. Full Ghidra was not rerun: original reconstructed machine instructions and previously verified Ghidra findings were used. Exact original-Jaguar waveforms, interrupt scheduling, and BigPEmu PCM equivalence are open. No game or hardware ROMs, commercial audio, private project databases, or older releases are bundled. The only required ROM is `AVP.jag`. See `docs/R169_JERRY_FM_ENVELOPE_VOLUME_ORDER.md` and `R169_VERIFICATION.md`.


## R170 — Signed-low-16 JERRY stereo pan arithmetic

The original DSP stores stereo pan in a 32-bit register, forms `$7fff-pan` with a full 32-bit `SUB`, then feeds the *signed low 16 bits* of both coefficients into `IMULT` for the music/effects channel accumulators. R169 had mistakenly masked the original pan descriptor with `&0x7fff`, changing behavior for out-of-range states with bit15 set. R170 removes only that mask and uses the existing portable `dsp_low16_signed()` conversion for the multiply inputs; both sample paths now match the instruction semantics. Legal game controller pan values are unchanged. An artificial FM descriptor pair differing only in the upper 16 pan bits produces identical negative stereo PCM in R170; R169 fails the regression. Strict GCC/Clang Linux release compiles and focused audio + UBSan pass; all reachable normal regression tests passed in separate segments, but two exceptionally slow unchanged gameplay geometry/projectile tests did not complete this session. No claim of an uninterrupted full suite pass or newly executed Ghidra/BigPEmu parity. All 31 original gameplay/platform translation units and all other host features remain unchanged. No copyrighted media or hardware ROMs are distributed; original `AVP.jag` is the only required ROM. See `docs/R170_JERRY_SIGNED_PAN_COEFFICIENTS.md` and `R170_VERIFICATION.md`.
