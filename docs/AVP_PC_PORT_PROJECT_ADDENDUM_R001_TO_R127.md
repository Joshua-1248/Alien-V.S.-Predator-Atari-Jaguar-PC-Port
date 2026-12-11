# Alien vs Predator (1994 Atari Jaguar) — PC Port Historical Addendum

**Cumulative development history: first native-port revision / M1 through R126**  
**Baseline for this document:** R126 (RE #17, 20 October 2026)  
**Purpose:** durable handoff, retrospective, technical decision log, regression history, current work, and future packaging rules.  
**Scope of certainty:** compiled from the surviving PC source-tree milestone report, archived historical notes and audit handoffs, R96–R126 release notes, original-retail-ROM investigations, and the user's gameplay reports. Details without a surviving per-revision record are clearly marked rather than invented.  
**Important:** R114 reconstructs the missing Jaguar Predator multispectrum video-format handling. R115 fixes the Predator cloak-hum looping voice lifetime without altering original cloak timing, vision modes or gameplay.

## A. Non-negotiable port requirements

1. **Original Atari Jaguar Alien vs Predator (1994) behavior is authoritative.** Preserve the original game logic of the Marine, Alien and Predator campaigns, original collision, enemy AI, door logic, weapons, pickups, interactions, audio events, animations and other retail gameplay. Original Jaguar ASM, retail ROM and correctly interpreted hardware operations outweigh host approximations; readable C is a reconstruction and must be checked when in doubt.
2. **No invented gameplay corrections.** Do not substitute new pathfinding, balance changes, arbitrary movement factors, probabilities, audio pitch multipliers, guessed waveforms, or watered-down collision to hide a port defect. The Alien Queen alone must remain confined to her original throne room; ordinary enemies must be able to use authored open passageways and elevators.
3. **No debugging/diagnostic patches in normal deliverables.** Fix source-supported faults directly. Do not alter working code or reorganize the project without approval; preserve existing control settings, cheats, saves, assets and other PC enhancements.
4. **Original retail tick is 10 Hz.** Host redraw rate / Smooth Presentation are presentation-only and may not change simulation timing, weapon cadence, collisions or AI decisions.
5. **Rights and attribution.** Bundle neither the commercial `AVP.jag` nor extracted commercial graphics/audio, private GPU/DSP images, proprietary wave ROM, save files, caches, or private Ghidra project databases. Preserve all existing credits, licenses and provenance notices. Original game assets remain owned by their rights holders.
6. **Release policy since R104:** include **current full source only**, GCC and Clang x86-64 Linux executable builds (both mode `0755`), current release notes, and **this complete updated historical addendum**. **Do not bundle ZIPs of older releases.** A source-only ZIP may also be supplied. Prefer four concurrent compiler jobs when appropriate; do not saturate all cores.
7. **R126 retains the R119 gameplay code baseline, not a claim of 100% hardware parity.** Differing original GPU/OP rasterization, DSP/JERRY synthesis and runtime traces still require verification. Regression PASS means only the listed coverage was exercised.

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
