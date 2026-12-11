# Alien vs Predator (1994 Atari Jaguar) — PC Port Historical Addendum

**Cumulative development history: first native-port revision / M1 through R230**  
**Baseline for this document:** R230 (RE #21, 27 October 2026)  
**Purpose:** durable handoff, retrospective, technical decision log, regression history, current work, and future packaging rules.  
**Scope of certainty:** compiled from the surviving PC source-tree milestone report, archived historical notes and audit handoffs, surviving release notes through R230, original-retail-ROM investigations, and the user's gameplay reports. Details without a surviving per-revision record are clearly marked rather than invented.  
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

This record includes the **full numeric R1–R175 span** below. Where a primary note or source comparison is available, the entry names the evidence and documented change. Where only milestone-level or later retrospective evidence remains, the entry explicitly says **individual changelog unavailable**; the underlying stage history is retained in Section C. Do not take undocumented revisions as proof that features first appeared in any precise R number. Older ZIPs are **not** embedded in current releases.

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


## R171 — Corpses persist across level transitions

User reported that all killed enemies vanished after leaving and returning to their level. R170 introduced an incorrect `AMP_DEAD` rejection in `src/game/amp.c::ram_save`, unlike the user-preserved original readable C, causing the entire dead-actor list to be omitted. R171 removes the exclusion and retains the original per-level 300-AMP placement save/rebuild machinery. Corpses remain as dead templates rather than resurrecting; restored corpse templates 52–57 do not acquire a live collision owner, matching original death cleanup. A multi-species synthetic regression (Alien acid, Marine, Predator, Facehugger and Queen), repeated exits/revisits and stationary-prop/consumable checks pass both GCC and Clang. The same regression fails against R170. Strict Linux GCC/Clang builds, AMP/Alien/Marine/level focused tests and UBSan pass. Both GCC and Clang suites excluding the three long-running geometry/projectile/HUD raster tests pass. Complete uninterrupted regression tests and real hardware A/B remain unverified; preserve the established performance limitations. Retail EEPROM reload and original `KillBastards` entry-square behavior have not been modified. All prior releases' game/frontend/DSP features are preserved. Only two existing gameplay/test source files changed plus documentation. No distributed commercial ROM or copyrighted media; `AVP.jag` remains the sole required runtime ROM. See `R171_RELEASE_NOTES.md`, `R171_VERIFICATION.md`, `docs/R171_CORPSE_PERSISTENCE_SOURCE_AUDIT.md`.


## R172 — Character selection animation and start-audio fade synchronization

User-confirmed R171 symptoms: the selected character portrait jumped directly to full size instead of visibly enlarging, and pressing the final PRESS FIRE gate started gameplay without first waiting for the character-selection score to fade. The source-level roots were (1) `Do_Selec` reused `Pause()` after a Fire-driven selection; its level-sensitive held-key skip discarded both 50- and 20-VBlank GPU jobs when the same key remained down; (2) `End_Sele` sent an `FXFA` presentation event but never invoked the already-reconstructed `FXFadeDo($FA)` music controller. The original `ScreenOff` call in `LEVELS` already waits for a music fade before `StopMusi` and gameplay; without a started fade it returned immediately.

R172 adds a selection-local `select_animation_pause` that consumes the selection press, preserves the original 50/20 video-tick durations and still accepts a distinct fresh A/B/C skip press during each phase. The original cartridge portrait resources, 32-step rotation tracks, three-portrait object positions, expanding GPU renderer, 11-step intro, and detailed background remain unchanged. `End_Sele` calls actual `FXFadeDo(0xFA)`, leaving `ScreenOff`'s existing `WaitFXFa`/`StopMusi` sequencing intact. Music fade (`0x7FFF` divided into 250-step ticks, 132 VBlanks to silence) has an independent core regression. Both GCC and Clang focused tests, undefined-behavior sanitizer runs and strict Release builds passed; new hold-vs-second-press tests fail on unmodified R171 but pass R172. This is a narrow frontend/audio-control restoration, not a claim of pixel-perfect Object Processor/JagPEG output, exact hardware DSP waveforms, or fully completed script/typewriter timing. No original game ROM or copied assets are distributed; `AVP.jag` remains the only required ROM. See `R172_RELEASE_NOTES.md`, `R172_VERIFICATION.md`, and `docs/R172_SELECT_FRONTEND_SOURCE_AUDIT.md`.


## R173 — Cartridge-backed character briefing/load prompt gate

R172's `SELP` callback already extracted the selected character's original retail briefing and `LOADING SIMULATION...` resource, but it returned immediately. The portable `End_Sele` routine could therefore execute the `SELS` confirmation sound and `SELT` `PRESS FIRE` prompt before the text finished revealing. On an early second Fire press it could even leave character selection while the loading message was incomplete.

R173 restores the missing hosted presentation synchronization in `src/platform/pc/pc_runtime.c::pc_front_event` before forwarding `SELS`. The host advances the existing `One_Tick` VBlank event until `avp_gpu_frontend_select_loading_ready` reports the original cartridge briefing has completely appeared, followed by the measured loading-message hold. Only after readiness does the original MJP `SELS`/`SELT`/Fire and R172 `FXFadeDo(0xFA)` sequence run. There is no extra input or sound effect, and the original `src/game/mjp.c` remains **byte-identical** to R172.

The original 21-character `LOADING SIMULATION...` remains visible when `PRESS FIRE` is appended; the strings must **not** replace one another. This is verified by the user's original BigPEmu recording `2026-10-21 15-37-18.mp4` (reference only; not distributed), which shows completed Marine briefing at roughly 31.5–32 seconds and `PRESS FIRE` first visible near 39.4 seconds. A video-calibrated 450-VBlank / ~7.5-second post-briefing hold at the recorded NTSC 60 Hz is used as a PC presentation approximation. It is **not claimed** to be a reverse-engineered hardware loading loop or guaranteed exact on real Jaguar or PAL timings. Rendering still advances on original `TICK` callbacks rather than host repaint count.

Strict GCC/Clang Release builds and focused tests pass; the legacy source gameplay files are byte-identical. Exact original loading/busy-wait latency remains unverified beyond the recorded emulator session. See `R173_RELEASE_NOTES.md`, `R173_VERIFICATION.md` and `docs/R173_SELECT_LOADING_VIDEO_CROSSCHECK.md`.


---

## R174 — First-frame character selection SGCF SCBITOBJ scanline continuity

# Alien vs Predator (1994 Atari Jaguar) PC port — R174

**October 22, 2026 — SELECT selected-portrait initial OP scanline continuity**

**Baseline:** R173. **Scope:** hosted SELECT rendering and its existing framebuffer regression only.

## Root cause

The final Jaguar character carousel SOBJ stores the selected card's source bitmap with the original SCBITOBJ 3.5 fixed-point scaling. For a 320x240 decoded portrait the CPU-authored OP uses 239 source lines; at scale 16/32 it draws **120 destination lines**, sampling exactly source lines **0, 2, 4, ..., 238**.

At the instant of the `SGCF` selection crossfade, the PC port reused the last SOBJ card rectangle but resampled its bitmap as `floor(output_line * 239 / 120)`, producing **0, 1, 3, ..., 237**, even with no zoom movement and crossfade phase zero. Thus the selected image visibly changed its vertical texture rows at the transition boundary, before the original 50-tick approach began. This discrepancy is intrinsic to two existing rendering paths and does not require inventing any Jaguar gameplay change.

## Narrow correction

`src/jaguar/avp_gpu/frontend_renderer.c::frontend_blit_select_zoom_cross` now recognizes the exact SGCF tick-zero case when the chosen valid SOBJ slot's published coordinate, `scale` and 239-line extent correspond to the outgoing 320-pixel carousel picture. For **that first frame only**, it uses the same original OP sampling `floor(n*32/scale)` as the immediately previous SELECT card, preserving each source scanline and its final partial repetition. The remainder of the 50-VBlank hosted GPU zoom interpolation, RGB16 cross arithmetic, subsequent SGFI fade, R173 450-VBlank presentation hold, Fire gate, original dialogue, title screen, music fade and gameplay all remain unchanged.

This establishes a specific first-frame OP handoff invariant. The **exact Jaguar GPU CROSS expansion curve beyond tick zero is still not reconstructed** and no 1:1 per-pixel claim is made for those later frames or the JagPEG decoder.

## Regression and preservation

`tests/test_frontend_renderer.c` uses a synthetic 320x240 portrait with distinctive 8-bit-safe source rows, caches the last carousel card's 120 displayed rows, then starts SGCF and compares **every scanline** before any `TICK`. It fails with unchanged R173's renderer at the first mismatch and passes on R174. GCC/Clang strict Release builds, focused MJP/music/frontend renderer tests, and both frontend UBSan test runs passed. All **33** original-derived C files under `src/game` are byte-identical to R173. No code structure changes, commercial assets, ROMs, extracted graphics/audio, or wave-ROM dependency were added. Full gameplay regression and interactive screenshot A/B were not run; see `R174_VERIFICATION.md`.

# R174 verification — 22 October 2026

| Check | Result | Scope |
| --- | --- | --- |
| GCC strict Linux x86-64 Release build | PASS | CMake Release, AVP_STRICT=ON, -j4 |
| Clang strict Linux x86-64 Release build | PASS | Same strict configuration |
| GCC/Clang `test_frontend_renderer` | PASS | Full prior renderer suite plus 120-row OP handoff invariant |
| GCC/Clang `test_mjp` | PASS | Original character selection state and Fire behavior unchanged |
| GCC/Clang `test_music` | PASS | Existing FullSynth fade path unchanged |
| GCC/Clang frontend UBSan | PASS | `-fsanitize=undefined -fno-sanitize-recover=all` |
| New test linked with unchanged R173 renderer | EXPECTED FAIL | The added 120-row continuity assert fails, confirming detection |
| Original-derived `src/game` byte comparison | IDENTICAL | All 33 files against R173 |
| Archive integrity / Linux executable ZIP modes | PASS | Verified after packaging |

**Limits:** A complete live keyboard/gamepad run against Jaguar hardware, frame-by-frame Jaguar versus PC screenshots for all three species, full PC gameplay regression suite, and DSP/JagPEG exact parity were **not** established. The change corrects the demonstrable zero-motion OP sampling discontinuity; motion frames 1–50 still use the existing host interpolation. No new Jaguar source or Ghidra executable was generated in this revision. Source authority for SOBJ poses and 239-line SCBITOBJ is the recovered original C/ASM and R155/R173 source history; input picture resources still come from the user's private AVP.jag.


---

## R175 — Game Over and Hall of Fame presentation fidelity

# Alien vs Predator (1994 Atari Jaguar) PC port — R175

**October 22, 2026 — Game Over and Hall of Fame original-presentation pass**

**Baseline:** R174. **Scope:** hosted front-end display/fade sequence. Original Jaguar `src/game/` routines and score algorithms remain untouched.

## What was compared

The original 4 MiB `AVP.jag` ROM was inspected locally. Its original RDB data holds the SIMULATION TERMINATED multi-line string at ROM-resident text identity `$2AFC3`; it is **not** one generic single-line banner. The original reconstructed `src/game/mjp.c::Do_Lose` invokes two `MJPP` transitions of eight `One_Tick` calls each, with the two 301-tick source waits and the original text. A user-provided BigPEmu video from October 21 shows the High Scores path: title fades black, original engraved background brightens, five ranking rows move upward from below to their final positions, and the green `Press FIRE` prompt appears after they settle. The user-supplied Game Over reference and independent retail screenshot show the source-authored terminated text low on the black screen, around native Y178, with the species graphic above.

## Changes

- `src/jaguar/avp_gpu/frontend_renderer.c`, `include/jaguar/avp_gpu/state.h`: separate, VBlank-driven Game Over entry and exit fades for the two original `MJPP` events; display the original ROM-derived three-line text at the termination layout's lower coordinates using its unchanged 7-pixel glyph advance. Maintain original backdrop and species imagery.
- High Scores mode now begins with a 48-VBlank RGB16 fade of the *original loaded picture*, then moves the already-correct ranking rows upward from offscreen to their original final pixel positions, settling by VBlank 96. The green prompt appears only after the move finishes. The host animation profile is bounded by visual recording; the exact original Jaguar GPU interpolation/OP sprite phrase values are **not proven**.
- `src/platform/pc/pc_runtime.c`: when entering High Scores **from the title**, run a 40-VBlank title fade followed by a brief black hold before showing the Hall of Fame. Do not add another host fade to the Game Over path (it has its original MJP transitions).
- `src/platform/pc/pc_main.c`: when death ending returns while original `MAZE.S` `FadeDown` is still active, finish its existing fade steps by normal `VSync`/`MazeList` calls before switching to frontend. No new death rules, fade speed, or render effects.
- `tests/test_frontend_renderer.c`: verifies the Game Over source-text placement and eight-tick fades and the phased Hall of Fame picture/score/prompt reveal. The modified test fails on unmodified R174 and passes R175. No diagnostics/instrumentation was added to product code.

## Preservation / limits

All 33 original game-source files in `src/game` are byte-identical to R174. Character portraits, R171 corpse persistence, R172 selection fade, R173 loading text gate, R174 SOBJ handoff, audio, user options, score ranking and name-entry logic are preserved. GCC and Clang strict Linux release builds, focused MJP/music/renderer, campaign-end/fade tests and UBSan checks passed. Full long-running gameplay suite and a complete interactive 1:1 pixel/timing reference comparison were **not** performed. Frame timings and termination text offsets in hosted renderer are video-calibrated approximations, not certified hardware-exact Jaguar Object Processor/GPU state. Only original `AVP.jag` is required; neither the game ROM nor other commercial assets are distributed.

# R175 verification — October 22, 2026

| Check | Result | Scope |
| --- | --- | --- |
| Strict GCC Linux Release build | PASS | Full native binary |
| Strict Clang Linux Release build | PASS | Full native binary |
| GCC/Clang `test_frontend_renderer` | PASS | Hall of Fame fade, upward rows, prompt reveal; Game Over text and eight-VBlank transitions; prior renderer checks |
| R175 `test_frontend_renderer` against unchanged R174 renderer | EXPECTED FAIL | First new Hall of Fame intro assertion detects lack of phased state |
| GCC/Clang `test_mjp` and `test_music` | PASS | Original selection/lose CPU paths and sound fade unaffected |
| GCC/Clang `test_campaign_end` and `test_frontend_fade` | PASS | Original ending and RGB16 routines |
| GCC/Clang frontend renderer UBSan | PASS | Undefined behavior checks, `-fno-sanitize-recover=all` |
| Original game files against R174 | IDENTICAL | Every file in `src/game`, 33 total |
| Release ZIP integrity and executable permissions | PASS | After packaging |

**Boundaries:** Original authoring of Jaguar `Do_Lose` and `Do_Fame` is preserved; the hosted presentation algorithm is guided by source `One_Tick` events and user BigPEmu footage, not a complete recovered GPU microcode or a pixel-by-pixel hardware capture. No full gameplay regression, complete interactive Game Over / High Scores comparison, GPU cycle parity or precise audio/video synchronization pass was conducted for this release. The highlighted pass does not prove every effect is 1:1 with hardware. The original `AVP.jag` was used locally for research but is excluded from the release.


---

## R176 — Retail-measured constant-velocity Hall of Fame score scroll

# Alien vs Predator (1994 Atari Jaguar) — PC port R176

**Baseline:** R175, October 22, 2026. **Scope:** Game Over / Hall-of-Fame ongoing presentation fidelity.

## Original retail recording analysis

The user's original 60-fps BigPEmu recording `2026-10-21 15-32-16.mp4` was analyzed at individual frame positions rather than relying on a guessed easing profile. The bright orange third ranked entry's top edge moves from approximately screen Y=974 in frame 2810 to Y=446 in frame 2857, with successive frames typically differing by ~10–12 captured-screen pixels and without slowing over this interval. The final motion stops sharply on frame 2857. Rank rows in the recorded scene are separated by ~90 captured pixels, corresponding to 24 native Jaguar pixels; image scale is thus approximately 3.75. Motion is (974-446)/47/3.75 ≈ 3 native picture pixels per video frame.

## Narrow implementation

In the PC-only renderer `src/jaguar/avp_gpu/frontend_renderer.c`, the Hall-of-Fame row displacement is now `3 * max(80 - frontend_fame_intro_tick, 0)` native picture pixels, replacing the R175 piecewise quadratic easing expression. One common function supplies the offset to all five score rows *and* to the name-entry overlay. The earlier 48-VBlank picture fade, 96-VBlank prompt reveal, final row positions, colors, glyphs, rank/score computation, authored ROM resources, title fade, Game Over two eight-tick fades and current input behavior were not modified.

This is a footage-measured motion correction, **not** proof of an instruction-exact Jaguar Object Processor/GPU implementation. In particular the full animation's phase alignment, image brightening curve and exact output of original blitter/OP list remain separately unverified.

`tests/test_frontend_renderer.c` now checks raster coordinates at animation ticks 32, 48, 79 and 80, including a sharp stop in the next interval. The test fails at tick 32 against the original R175 renderer and passes against R176 under GCC and Clang. No instrumentation was inserted into the game.

## Verification

- Strict native Linux GCC/Clang Release builds: **PASS**.
- GCC/Clang focused `test_frontend_renderer`, `test_mjp`, `test_music`, `test_campaign_end`, `test_frontend_fade`: **PASS**.
- GCC/Clang front-end renderer undefined-behavior sanitizer: **PASS**.
- New renderer test against unchanged R175 production renderer: **EXPECTED FAIL** at tick-32 row raster check.
- All original `src/game` source files: **BYTE-IDENTICAL** to R175.
- Full long-running game regression suite, interactive actual-game playthrough and cycle-accurate Jaguar OP trace: **NOT performed**; no 100% parity claim.

## Release policy

Distribute current source, two x86-64 native Linux executables (mode 0755), release notes, historical R001–R176 project addendum, preserved research and existing credits/licenses. No commercial `AVP.jag` ROM, other copyright-protected dumps, private Ghidra project or older release ZIPs. The user's own canonical original 4 MiB `AVP.jag` is the only required ROM (SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`).

# R176 verification — October 22, 2026

| Check | Result |
| --- | --- |
| GCC/Clang strict Release builds | PASS |
| GCC/Clang renderer tests incl. 32/48/79/80 raster checks | PASS |
| New R176 test with unchanged R175 renderer | EXPECTED FAIL at tick 32 |
| GCC/Clang MJP selection/lose CPU test | PASS |
| GCC/Clang music, campaign-end and frontend-fade tests | PASS |
| GCC/Clang renderer UBSan (`-fno-sanitize-recover=all`) | PASS |
| All 33 `src/game` files vs R175 | IDENTICAL |
| Complete, long-running gameplay suite | NOT RUN |
| Full interactive original-vs-PC image/timing comparison | NOT RUN |
| Retail waveform/OP instruction-level exactness | NOT PROVEN |

The recorded vertical rate is measured from BigPEmu video and scaled back to Jaguar-native coordinates; scroll phase length is presentation-calibrated. No compiled runtime diagnostic instrumentation was added.


---

## R177 — Remove extra hosted Game Over text offset

# Alien vs Predator (1994 Atari Jaguar) — PC port R177

**Baseline:** R176, October 22, 2026. **Scope:** Game Over / Hall-of-Fame ongoing presentation fidelity.

## Retail comparison follow-up

After the Hall-of-Fame row-motion fix in R176, the remaining obvious frontend discrepancy was the vertical placement of the Game Over `SIMULATION TERMINATED` line. Re-checking the user-provided retail screenshot against the current renderer showed the earlier hosted special-case offset was almost certainly overcorrected: the authored text record already carries its own blank rows, so the line belongs near the top of the image on the normal MJP text grid rather than being pushed deep into the lower half of the screen.

## Narrow implementation

In the PC-only renderer `src/jaguar/avp_gpu/frontend_renderer.c`, the special hosted Y/X offsets for `AVP_MJP_SIM_TERMINATED` small-font text were removed. The renderer now uses the ordinary `14 + line*14` MJP line grid and the original per-glyph X positions supplied by `Show_Tex`, letting the authored blank rows in cartridge text record `$2AFC3` determine placement. The existing two same-page eight-VBlank fades, Hall-of-Fame timing, title/high-score transition behavior, authored ROM strings, and all original `src/game` logic remain unchanged.

`tests/test_frontend_renderer.c` was updated accordingly: it now confirms the first visible `S` appears at native X=63,Y=28, that the incorrect old lower-screen raster stays clear, and that the same two eight-tick fades still black the line out and restore it exactly as before. No diagnostics or instrumentation were added to production code.

## Verification

- Strict native Linux GCC/Clang Release builds: **PASS**.
- GCC/Clang focused `test_frontend_renderer`, `test_mjp`, `test_music`, `test_campaign_end`, `test_frontend_fade`: **PASS**.
- All original `src/game` source files: **BYTE-IDENTICAL** to R176.
- Full long-running game regression suite, interactive actual-game playthrough and cycle-accurate Jaguar OP trace: **NOT performed**; no 100% parity claim.

## Release policy

Distribute current source, two x86-64 native Linux executables (mode 0755), release notes, historical R001–R177 project addendum, preserved research and existing credits/licenses. No commercial `AVP.jag` ROM, other copyright-protected dumps, private Ghidra project or older release ZIPs. The user's own canonical original 4 MiB `AVP.jag` is the only required ROM (SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`).

# R177 verification — October 22, 2026

| Check | Result |
| --- | --- |
| GCC/Clang strict Release builds | PASS |
| GCC/Clang focused `test_frontend_renderer` | PASS |
| GCC/Clang focused `test_mjp` | PASS |
| GCC/Clang focused `test_music` | PASS |
| GCC/Clang focused `test_campaign_end` | PASS |
| GCC/Clang focused `test_frontend_fade` | PASS |
| All 33 `src/game` files vs R176 | IDENTICAL |
| Complete, long-running gameplay suite | NOT RUN |
| Full interactive original-vs-PC image/timing comparison | NOT RUN |
| Retail waveform/OP instruction-level exactness | NOT PROVEN |

The changed production surface is limited to the PC-only frontend renderer. The original game-owned code under `src/game/` was not modified.


---

## R178 — Live pause framebuffer and new-campaign maze reset

# Alien vs Predator (1994 Atari Jaguar) — PC port R178

**Baseline:** R177, October 22, 2026. **Scope:** two user-reported lifecycle regressions: stale character-selection artwork behind PAUSED, and doors left open across separate campaigns.

## Root causes and focused corrections

**Pause image:** PC high-resolution 3D rendering writes the live world to `world_fb` and presents it directly. MAZESCRN.S::SaveOvers was passed the native `fb`, which could still contain the previous SELECT briefing. The unchanged Jaguar `PSVO`/`PLNK`/`PRVO` pause renderer therefore saved and displayed the previous frontend pixels. On the existing `PSVO` event only, `src/platform/pc/pc_video_x11.c` now transfers the current high-resolution world framebuffer into the native pause framebuffer with the existing nearest-neighbour scaler before letting the original pause handler save overlays. Normal native-resolution gameplay, framebuffer rendering, pause menus, input and restore logic are unchanged.

**New campaign doors:** `InitPlayer` calls `InitDoors`, which correctly resets its internal level-to-level door-state table. However, the PC resources retain writable `AvpMazeCandidate.decoded` buffers for the duration of the process; open door bytes previously written into that decoded map remained open after Game Over. When `pc_begin_campaign(...,from_title=1)` began a fresh campaign it rebound those dirty decoded buffers, overriding the bookkeeping reset. R178 adds a PC-only, transactional `avp_pc_restore_new_campaign_mazes` routine in `pc_resources.c` that decodes the original maze records from the user's own `AVP.jag`, validates all sizes, and only then restores existing cached allocations in place. The hook runs at new campaign start **before** `InitPlayer/InitDoors` and does not run on level revisits, stage switches or quickload. Existing `SaveDoors`/`ResetDoors` intra-campaign persistence remains untouched. No new ROM or asset is required.

## Verification

- Canonical uploaded original retail `AVP.jag`: **15/15** authored retail mazes recovered and restored; **367/367** deliberately altered real door-state bytes returned to the source-ROM values.
- New synthetic ROM-free tests: multi-map reset, transactional failure without partial overwrite, pause high-resolution world downsampling and Jaguar `SaveOvers`/`RestoreOvers` frame preservation: **PASS** GCC/Clang.
- Existing focused tests: `test_pc_presentation_scale`, `test_jaguar_compat`, `test_levels_doors`, `test_campaign_end`, `test_mjp`, `test_frontend_fade`, `test_frontend_renderer`, `test_quickstate`: **PASS** GCC/Clang.
- Both strict Release Linux native builds: **PASS**.
- Both new focused tests with GCC and Clang UBSan and abort-on-UB: **PASS**.
- All **33 original-derived `src/game` source files** byte-identical to R177.
- Complete long-running test suite and interactive end-to-end pause/campaign restart on the desktop: **NOT** performed in this session; original Jaguar/OP exactness not established by these checks.

## Distribution

Current source, two executable x86-64 Linux builds (GCC/Clang, mode 0755), release notes, cumulative R001–R178 addendum, preserved research, attribution and licenses. Does **not** include commercial game assets or ROM, extra wave ROM, private Ghidra databases, player saves, older release ZIPs or caches. Only original 4 MiB `AVP.jag` is required (canonical SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`).

# R178 verification — 2026-10-22

| Item | Result |
| --- | --- |
| GCC strict Release build | PASS |
| Clang strict Release build | PASS |
| Canonical original ROM 15/15 mazes | PASS |
| 367/367 actual original-ROM door-state bytes restored | PASS |
| GCC/Clang `test_pc_maze_restart` | PASS |
| GCC/Clang `test_pc_pause_world_snapshot` | PASS |
| GCC/Clang `test_pc_presentation_scale` | PASS |
| GCC/Clang `test_jaguar_compat` | PASS |
| GCC/Clang `test_levels_doors` | PASS |
| GCC/Clang `test_campaign_end` | PASS |
| GCC/Clang `test_mjp` | PASS |
| GCC/Clang `test_frontend_fade` | PASS |
| GCC/Clang `test_frontend_renderer` | PASS |
| GCC/Clang `test_quickstate` | PASS |
| GCC/Clang UB sanitizer on new tests | PASS |
| All 33 original `src/game` files against R177 | IDENTICAL |
| Complete long-running regression suites | NOT RUN |
| Live game pause/door retest under actual desktop play | NOT RUN |

The actual ROM was used for verification only and is not packaged. New regression tests are synthetic and ship without proprietary bytes. Changes are restricted to PC host/runtime/resources and tests, with no diagnostics/instrumentation inserted in production.


---

## R179 — Original VBlank fades on vent and computer entry

# Alien vs Predator (1994 Atari Jaguar) — PC port R179

**Baseline:** R178, October 22, 2026. **Scope:** original vent/duct and computer-entry fades on the PC host.

## Original Jaguar behavior and previously invisible fades

The recovered original `MAZE.S` logic in `src/game/maze.c::PlayAvP` calls `FadeDown()` whenever a passage goes into or out of a duct and separately when a computer panel opens. `FadeDown()` programs the existing `MAZESCRN.S::MazeList` fade level to run from zero to `$80`, by `+2` each display VBlank, before a new level or computer screen takes over. The original level movement, door state, terminal interaction and fade-back are already implemented.

The PC host performed level/terminal transitions synchronously and did not continue to present the outgoing gameplay image throughout these VBlank fades. Thus the CPU-owned fade state advanced but the player could see an immediate black/terminal/next-level transition instead of the original gradually darkening picture.

## Narrow PC-only correction

- **Vents/ducts:** on original `FadeDown`, copy the current native or high-resolution gameplay image once. During the 64 original VBlank steps, present that stable outgoing image using the existing Jaguar CRY/QCONV game-CLUT modifier and then the final black endpoint *before* releasing the old level. This avoids recomputing an expensive 3D frame for every transition step and does not consume extra gameplay simulation ticks. The incoming level uses the original fade-in state already present in the PC port.
- **Terminals/computers:** the existing host `enter_retail_computer` calls `FadeDown()` and waited until `faded`, but never displayed the outgoing world while advancing. It now uses the same captured-gameplay fade and explicit final-black endpoint before calling the unchanged `Computer()`. Terminal control, text, audio events and its existing fade-in on exit are untouched.
- The host video capture/presentation methods were named generically as `avp_pc_video_begin_gameplay_fade` / `avp_pc_video_end_gameplay_fade` because they now serve both original transition types. No original 68000-derived gameplay source, maze data, save format, doors, or global game timing was changed. No invented fade curves, rates or additional ROMs were introduced.

## Verification boundary

- GCC strict native Linux Release build: **PASS**.
- Clang strict native Linux Release build: **PASS**.
- GCC/Clang focused `test_pc_maze_restart`, `test_pc_pause_world_snapshot`, `test_pc_presentation_scale`, `test_jaguar_compat`, `test_levels_doors`, `test_campaign_end`, `test_mjp`, `test_frontend_fade`, `test_frontend_renderer`, `test_quickstate`: **PASS**.
- GCC and Clang undefined-behavior sanitizer tests for Jaguar CRY/framebuffer and MAZE campaign-ending fade state: **PASS**.
- All **33 original gameplay `src/game` files** byte-identical to R178.
- A previous canonical-`AVP.jag` unattended X11 boot run confirmed retail ROM reading and resource recovery, but **did not reach a vent or a terminal**, so does not verify the visible transitions interactively. Live vent/computer timing and exact hardware visual equivalence remain **unverified**; the 64-step CPU rate is original-derived, while the frame snapshot is a host presentation implementation.
- Full long-running gameplay regression suite: **NOT RUN**.

## Distribution

Current source, GCC and Clang native x86-64 Linux executables (both mode `0755`), release notes, the complete R001–R179 historical addendum, preserved research and attribution/licensing. No commercial `AVP.jag`, additional wave ROM, proprietary extracted game assets, saves/caches, private Ghidra databases, or older release archives are included. The user's existing canonical original 4 MiB `AVP.jag` (SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`) remains the only required ROM.

# R179 verification — October 22, 2026

| Check | Result |
| --- | --- |
| GCC strict Release build | PASS |
| Clang strict Release build | PASS |
| GCC/Clang focused `test_pc_maze_restart` | PASS |
| GCC/Clang focused `test_pc_pause_world_snapshot` | PASS |
| GCC/Clang focused `test_pc_presentation_scale` | PASS |
| GCC/Clang focused `test_jaguar_compat` | PASS |
| GCC/Clang focused `test_levels_doors` | PASS |
| GCC/Clang focused `test_campaign_end` | PASS |
| GCC/Clang focused `test_mjp` | PASS |
| GCC/Clang focused `test_frontend_fade` | PASS |
| GCC/Clang focused `test_frontend_renderer` | PASS |
| GCC/Clang focused `test_quickstate` | PASS |
| GCC/Clang UBSan Jaguar CRY/framebuffer and MAZE end fade | PASS |
| All 33 original `src/game` files vs R178 | IDENTICAL |
| Prior original retail-ROM unattended startup | PASS through resource load, NOT a fade test |
| Interactive vent/terminal visual comparison | NOT RUN |
| Complete long-running regression suites | NOT RUN |
| Exact Jaguar OP/CLUT pixel parity | NOT PROVEN |

The previously absent visible fade is a host-only presentation change. No production diagnostic instrumentation was added.


---

## R180 — FILES 234 glyph source stride and High Scores exit fade

# Alien vs Predator (1994 Atari Jaguar) — PC port R180

**Baseline:** R179 (RE #19, October 22, 2026). **Scope:** original retail main-menu/High-Scores glyph-cell fidelity and the High-Scores exit fade.

## Retail ROM font root cause

The exact 4 MiB `AVP.jag` FILES 234 font payload (GZIP-decoded 320x96 CRY16, 61,440 bytes) has glyph source starts **11 pixels apart**, while the R179 portable renderer used `(glyph_index & 31)*10`. The old stride reads shifted/slivered neighboring glyphs, explaining the user's scrambled white main-menu strings and multicolored scoreboard words/numbers. The glyph itself is ten pixels wide; the eleventh is its source spacing. The CPU destination advance was already 11 and is preserved. R180 uses `(glyph_index & 31)*11` in both `fame_font_glyph` and `title_menu_glyph`, with physical source-row bounds checked. Exact same cartridge font, original authored strings, color bands and score digits; no synthesized substitute typeface.

The original ROM brush was privately decoded and examined at source-cell level. A locally rendered source-font sample before/after the change shows that the original labels `SELECT CHARACTER`, `RESTORE GAME`, `HIGH SCORES`, and `CREDITS` become legible with the corrected source stride. Extracted commercial font data/images are **NOT** packaged.

## Recorded exit fade

The original 60-fps BigPEmu reference video `2026-10-21 15-32-16.mp4` contains a real High Scores exit: the picture is still lit at approximately 50.2 seconds, fades to black by approximately 50.9 seconds, then remains black before the title/intro resumes. R179 switched to the title immediately and omitted this fade. R180 now performs a **40-VBlank host-only RGB16 fade of the completed High Scores composition** before loading title resources. It includes the background, rankings, score/name glyphs and green PRESS FIRE, and uses the preexisting `avp_gpu_rgb16_fraction` arithmetic. The fade is distinct from the established title-to-High-Scores entrance. The original score insertion, EEPROM, fire confirmation, frontend CPU logic and title splash remain untouched.

The fade interval follows the recording. It is not a source-proven GPU microcode cycle count; interactive A/B is still necessary for exact 1:1 timing.

## Implementation and tests

Production changes are limited to `src/jaguar/avp_gpu/frontend_renderer.c`, `include/jaguar/avp_gpu/state.h`, and `src/platform/pc/pc_runtime.c`. The existing `tests/test_frontend_renderer.c` font-cell fixture was updated to the authentic 11-pixel stride and now checks the rendered High Scores exit at full, intermediate and black fade phases. The R180 renderer regression passes GCC/Clang; the same revised test fails against the unchanged R179 production renderer on the wrong font-cell origin.

- Strict native Linux GCC/Clang Release builds: **PASS**.
- GCC/Clang focused `test_frontend_renderer`, `test_mjp`, `test_music`, `test_frontend_fade`, `test_campaign_end`, `test_levels_doors`: **PASS**.
- GCC renderer UBSan: **PASS**.
- Clang AddressSanitizer + UBSan combined renderer regression: **PASS**.
- Clang UBSan-only renderer regression (`-O1`) aborts at `free(): invalid pointer` in **both unchanged R179 and R180**. This pre-existing configuration-specific failure is not declared a pass or attributed to R180. A separate combined Clang ASan+UBSan build passes. Further isolated investigation is necessary before certifying the UBSan-only configuration.
- All original `src/game` files: **BYTE-IDENTICAL** to R179.
- Full long-running game regression, real-device hardware trace, and interactive visual A/B: **NOT performed**.

## Distribution

Only current complete source, both Linux executables (mode 0755), current release notes, verification, cumulative R001–R180 addendum, preserved research and attribution/licenses. No commercial ROM, extracted artwork/fonts, wave-ROM, saves, older release ZIPs or private Ghidra files. Supply your own original `AVP.jag` (SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`).

# R180 verification — October 22, 2026

| Check | Result |
| --- | --- |
| GCC strict Release build | PASS |
| Clang strict Release build | PASS |
| GCC/Clang focused frontend renderer | PASS |
| GCC/Clang MJP/musical and campaign-ending checks | PASS |
| GCC/Clang frontend fade and level/door checks | PASS |
| Revised renderer test with unchanged R179 renderer | EXPECTED FAIL (wrong source glyph offset) |
| ROM font 234 source-cell inspection | 11-pixel origin confirmed; locally rendered labels legible |
| High Scores exit black/fade synthetic frame checks | PASS |
| GCC UBSan renderer | PASS |
| Clang combined ASan+UBSan renderer | PASS |
| Clang UBSan-only -O1 renderer | PRE-EXISTING ABORT in R179 and R180 |
| Original 33 src/game files versus R179 | BYTE-IDENTICAL |
| Full long-running gameplay suite | NOT RUN |
| Interactive BigPEmu vs PC live screenshot A/B | NOT RUN |
| Exact Jaguar OP timing/microcode equivalence | NOT PROVEN |

Do not treat synthetic renderer checks as a substitute for an interactive Jaguar-hardware comparison.


---

## R181 — Vent/computer VBlank-paced original fade counter

# Alien vs Predator (1994 Atari Jaguar) — PC port R181

**Baseline:** R180 (RE #19, October 22, 2026). **Scope:** vent/duct and computer fade presentation pacing.

## Retail-ROM-derived rate versus the R179 host slowdown

The user's original canonical 4 MiB `AVP.jag` (SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`) was verified and its 68000 executable gzip at cartridge offset `$3804` decompressed successfully to 99,072 bytes. The recovered `MAZE.S`/`MAZESCRN.S` C representation in `src/game/maze.c::FadeDown()` and `src/game/mazescrn.c::MazeList()` expresses the original progression: `fade_level=0`, `fade_lim=$80`, `fade_rate=+2`, one advance per Jaguar display VBlank, total 64 increments. This corroborates the fade *counter*; it does not prove original live scene visibility for all 64 frames or original level-loading time.

R179's hosted screenshot transition called `VSync()` for every step. The PC implementation of `VSync()` repaints a full-size high-resolution fade frame and **then unconditionally sleeps an extra 16.7 ms**. On costly render/scale/X11 configurations the displayed vent fade therefore took *64 times (render time + 16.7 ms)* rather than 64 NTSC display periods. This was an unintended host-only slowdown, not original Atari Jaguar behavior. The same unnecessary waits affected the computer-entry fade.

## Narrow PC-only correction

A common host transition routine `pc_finish_visible_gameplay_fade` now uses the monotonic nanosecond clock and the original 60-Hz Jaguar VBlank duration to govern the fade. At each presentation opportunity, it advances `MazeList()` through the VBlank steps that have actually elapsed, presents only the latest due framebuffer, and sleeps **only until the next VBlank deadline**. If an expensive frame overruns one or more VBlanks, the missed presentation frames are skipped while the original fade counter still receives every `+2` increment. It does not slow the animation by adding a per-frame sleep after the render work. Original intensity math, final black endpoint, audio, levels, terminal behavior, door persistence, and render interpolation are preserved.

No fixed accelerated fade rate or arbitrary 8/12/16-frame shortcut has been substituted for the Jaguar's 64-step counter. This corrects PC wall-clock pacing rather than claiming new GPU/OP fidelity. **It does not claim that the entire 64-tick outgoing-room hold introduced by R179 has been proven 1:1 to the original hardware load overlap.** That aspect of the original's immediate `LeaveLevel`/`LoadLevel` ordering remains a separate source-informed fidelity issue requiring live vent footage and loader timing comparison.

A header `include/pc/pc_fade_clock.h` centralizes the original VBlank count and capped wall-time-to-tick calculation; a native `tests/test_pc_fade_clock.c` checks tick boundaries, saturation and catch-up after an expensive frame. There are no diagnostic or instrumentation patches in the shipped game.

## Verification

- Strict GCC/Clang native Linux Release builds: **PASS**.
- GCC/Clang focused `test_pc_fade_clock`, `test_campaign_end`, `test_levels_doors`, `test_pc_pause_world_snapshot`, `test_frontend_fade`, `test_mjp`: **PASS**.
- GCC/Clang undefined-behavior sanitizer for the fade clock regression: **PASS**.
- Original `src/game` files: all 33 **BYTE-IDENTICAL** to R180.
- Complete long-running gameplay regression suite and live vent/terminal comparison in BigPEmu: **NOT RUN**. The dynamic fade's latency under the user's actual display resolution must still be playtested.

## Release policy

Current complete source, GCC/Clang x86-64 Linux executables (0755), R181 release/verification notes, cumulative R001–R181 addendum, preserved research, licenses and credits. No commercial ROM, extracted artwork, supplemental wave ROM, private Ghidra databases, save files or old release ZIPs. Supply the existing `AVP.jag` privately.

# R181 verification — October 22, 2026

| Check | Result |
| --- | --- |
| GCC strict Release build | PASS |
| Clang strict Release build | PASS |
| GCC/Clang VBlank fade clock regression | PASS |
| GCC/Clang `test_campaign_end` | PASS |
| GCC/Clang `test_levels_doors` | PASS |
| GCC/Clang `test_pc_pause_world_snapshot` | PASS |
| GCC/Clang `test_frontend_fade` | PASS |
| GCC/Clang `test_mjp` | PASS |
| GCC/Clang fade-clock UBSan | PASS |
| Original source under `src/game` | 33 files byte-identical to R180 |
| ROM SHA-256 and executable gzip | VERIFIED (canonical original image) |
| Full long-running game regression | NOT RUN |
| Live vent/terminal actual-game visual A/B | NOT RUN |
| Exact OP/GPU loading overlap equivalence | NOT PROVEN |

The correction prevents the PC 16.7ms per-frame sleep from accumulating on top of expensive software presentation. It preserves the 64-step source fade counter, but is not a claim of final original Jaguar timing parity in every loading condition.


---

## R182 — ROM-to-PC transition-order audit and correction

# Alien vs Predator (1994 Atari Jaguar) — PC port R182

**Baseline:** R181. **Scope:** Source-authoritative original Jaguar vs PC-host transition sequencing, first targeted correction and persistent comparison record.

## Important correction

R179–R181 completed the whole vent/duct fade **before** calling `LeaveLevel()` and rebuilding the next level. The original recovered `MAZE.S::PlayAvP` instead calls `FadeDown()`, immediately `LeaveLevel()`, immediately `LoadLevel()`, then reaches `load_complete`, calls `ResetMaze()` and only THEN checks `in_fade` and blocks for any remaining fade steps. The original hardware display and DMA/OP can be executing while CPU loading proceeds.

The previous PC ordering counted 64 fade VBlanks in addition to the level-loading interval. R181 removed duplicated sleeps but did not fix the sequencing. R182 starts/captures the outgoing-frame fade before leaving the level, records its monotonic NTSC VBlank epoch, immediately transfers and initializes the new level, then accounts for elapsed VBlanks during that loading work when finishing only the remaining fade before `fade_level=$80;fade_lim=0;fade_rate=-2`.

The computer-entry path is intentionally DIFFERENT: original `PlayAvP` explicitly waits for the fade before calling `Computer()`. R182 retains that ordering. `FadeDown`, `MazeList`, 64-counter VBlank arithmetic, audio effects, door and corpse persistence, automap, source-game C, rendering quality and user settings remain unchanged.

**Caution:** This repairs a confirmed CPU/host sequencing mismatch. The software PC loading process is not a cycle-accurate Jaguar 68000/GPU/OP reproduction, and the outgoing screenshot is still a hosted presentation approximation. The true visual time seen on real hardware also depends on the original loading work. We have NOT established 1:1 vent timing from a live BigPEmu-versus-PC comparison, and should not claim that the transition is fully solved merely because compiler tests pass.

## ROM provenance and comparison confidence

The user's canonical `AVP.jag` was SHA-256 verified. The two original compressed ordinary-68000 streams also match previously recovered frozen-image hashes: `RDB.TEXT` offset `0x3804`, decompressed length 99072, SHA256 `c8c8de5b3723c56070ec9b6195e8d191101071c3d9e2b9de90b9bd400cdf4b53`; `RDB.DTA` offset `0xE840`, decompressed length 60248, SHA256 `772745e9d429bce8efe884bc66461e754372e9cc22563dd50bd1268ab29bb8ba`. These hashes confirm exact original bytes, not automatically exact native-C meaning. Ordering is established against the preserved original readable-C MAZE reconstruction, not a new cycle-accurate ROM-executed trace.

## Verification

- GCC and Clang strict Release Linux executables: **PASS**.
- Both compilers' focused: `test_pc_fade_clock`, `test_campaign_end`, `test_levels_doors`, `test_pc_maze_restart`, `test_pc_pause_world_snapshot`, `test_frontend_fade`, `test_frontend_renderer`, `test_mjp`, `test_music`, `test_quickstate`: **PASS**.
- Only production source modified: `src/platform/pc/pc_main.c`. All 33 original-derived `src/game` files byte-identical to R181.
- Canonical-ROM unattended X11 smoke: original ROM verified, 15 mazes and 74 panel textures recovered, retail frontend entered. Run deliberately terminated before gameplay; **NOT** a live duct/terminal comparison.
- Full long-running gameplay suite: **NOT RUN**. Original GPU/OP instruction-level fidelity: **NOT PROVEN**.

No proprietary ROM, art/audio resources, extra wave image, game saves, prior release archives, or private Ghidra data in this release. Both ELF executables retain 0755 permissions.

# R182 verification — October 22, 2026

| Check | Result |
| --- | --- |
| Original 4MiB `AVP.jag` SHA256 | MATCH |
| `RDB.TEXT` 99072-byte gzip SHA256 | MATCH |
| `RDB.DTA` 60248-byte gzip SHA256 | MATCH |
| GCC strict Release build | PASS |
| Clang strict Release build | PASS |
| GCC/Clang ten focused fade/door/ending/pause/renderer/music/quickstate tests | PASS |
| Production edit scope | `src/platform/pc/pc_main.c` only |
| All 33 original `src/game` files | BYTE-IDENTICAL to R181 |
| Live X11 canonical-ROM startup | Retail ROM and original frontend reached; test intentionally stopped |
| Live entered duct or terminal comparison | NOT RUN |
| Full long-running regression | NOT RUN |
| Exact Jaguar GPU/OP fade trace | NOT PROVEN |

The source sequence was checked against original reconstructed `PlayAvP`, not a new whole-ROM disassembly. No production diagnostics or new game-state changes were inserted.

# R182 — Original Jaguar ROM to PC-port fidelity crosswalk

## Source-of-truth hierarchy

1. **Retail `AVP.jag` actual bytes**: authoritative for original code, data, resources. On this pass ROM SHA-256 is `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`. `RDB.TEXT` and `RDB.DTA` gzip streams at offsets `0x3804` and `0xE840` independently decompress and match the known frozen binary hashes (99072 and 60248 bytes).
2. **Original assembly/Ghidra instruction mapping**: needed where reconstructed C is ambiguous. Retained frozen 68000 images and prior Ghidra reports are references. **This pass does not claim to have disassembled the entire gameplay ROM instruction-by-instruction.**
3. **Readable 68000 C reconstruction**, particularly `MAZE.S` → `src/game/maze.c`, `MAZESCRN.S` → `src/game/mazescrn.c`, `LEVELS.S` → `src/game/levels.c`, `MJP.S` → `src/game/mjp.c`. Useful for CPU order and semantics; not sufficient to certify GPU/OP raster timing.
4. **PC host runtime**, `src/platform/pc/pc_main.c`, `src/platform/pc/pc_runtime.c`, and `src/platform/pc/pc_video_x11.c` plus Jaguar GPU host renderer. Every host-only workaround should be checked against the original order before changing gameplay.

## Crosswalk: original versus R181 versus R182

| Original subsystem | Original reference sequence | R181 PC implementation | R182 result and limits |
| --- | --- | --- | --- |
| Duct level transition | `new_level` crossing duct boundary → duct SFX → `FadeDown()` → `LeaveLevel()` → `LoadLevel()` → `load_complete` → `ResetMaze()` → wait only while `!faded` → `fade_level=0x80`, `fade_lim=0`, `fade_rate=-2` | Performed full `pc_finish_visible_gameplay_fade()` **before** `LeaveLevel` and level load; therefore faded AND loaded sequentially rather than overlapping | Fade epoch and outgoing image captured before `LeaveLevel`; waits after `ResetMaze`; elapsed loading time counted toward original 64-VBlank fade. Exact TOM/OP output and real hardware loading time remain unverified. |
| Terminal/computer entry | terminal request → stop looping SFX → `FadeDown()` → wait until `faded` → `Computer()` → exit SFX → fade-in | Waited to black before `Computer()` | **Unchanged ordering**. No need to conflate with duct path. |
| Fade counter | `FadeDown`: level 0, limit `0x80`, rate `+2`; `MazeList`: increment once each VBlank until limit | Source-preserved `FadeDown` and `MazeList`, monotonic clock replay in host | **Unchanged CPU fade arithmetic**. Approximate host 60Hz projection and frame snapshot are not full hardware reproduction. |
| Door persistence | `LeaveLevel()` executes `SaveDoors`, actor save, then `cur_level=new_level`; `LoadLevel()` restores original per-level objects/state | R178 corrected new-campaign cached map reset; ordinary interlevel doors persist | **Unchanged** by R182. Independent test passes, whole-playthrough comparison still needed. |
| Corpse persistence | `ram_save` retains valid dead placements; restore uses dead template/flags | R171 adjusted save/filter/rebuild | **Unchanged** by R182. Original-C crosswalk and tests exist, not a fresh instruction trace. |
| Title, character selection | MJP object/resource/tick scripts include original authored tracks and timed phases | Renderer mixes original sprite records with PC-host interpolations | **Open**: original GPU scaling/raster, zoom and exact fades need frame comparison. Do not invent durations. |
| Game Over, Hall of Fame | MJP `Do_Lose`, `Do_Fame`, text and score operations | PC renderer uses original text and source-derived CPU state, but some fade/row timing remains recording-calibrated | **Open**: full OP/GPU raster equivalence and high score handoff still unproved. |
| JERRY audio | JERRY DSP, original cartridge SFX and score descriptors | `fullsynth_host.c` approximates several hardware-dependent wave operations | **Open**: actual hardware waveform and mixed output remain unverified; do not boost global gain to mask it. |

## Exact duct CPU sequencing (source-reconstructed)

```
Original PlayAvP:
    if (entering_or_leaving_duct) FadeDown();
    LeaveLevel();
    LoadLevel();
load_complete:
    ResetMaze();
    if (in_fade) {
        in_fade = 0;
        while (!faded) display_wait_tick();
        fade_level = 0x80; fade_lim = 0; fade_rate = -2;
    }
```

R182 PC arrangement mirrors this ordering while using a monotonic time offset for the synchronous host loader. In particular this revision does **not** replace the 64 original increments with an invented 8- or 12-frame fade. That would be unsupported without additional original evidence.

## Next precision work to reach 1:1 fidelity

- Produce controlled ROM/BigPEmu and PC captures of an actual named duct transition in both directions with common species, level, entry cell, resolution and nominal 60-Hz capture; compare first fade frame, black endpoint and first destination frame, separating original Jaguar loading overlap from CPU fade state.
- Reconstruct/disassemble the original transition's 68000 handler branch and the GPU/OP fade modifier implementation where the readable C is insufficient; verify screenshot-based fade image and CRY RMW operations at each phase.
- Repeat per-feature ROM → recovered assembly → C → PC-host crosswalk for menu/font resource addressing, character selection and ending scenes, door initialization/persistence, enemy collision/AI, and FullSynth voice arithmetic. Fix only a demonstrated deviation, with matched regression and compiler builds, never change already-correct gameplay opportunistically.

**Limits:** Byte-identical decompressed ROM streams prove the correct source material, not the correctness of every reconstructed function. Passing focused tests proves these paths behave as specified by the tests, not global 1:1 fidelity. The user’s supplied ROM is a local verification input, never a redistributable output.


---

## R183 — Source-backed original campaign-end audio cleanup

# Alien vs Predator (1994 Atari Jaguar) — PC port R183

**Baseline:** R182, October 22, 2026. **Focus:** original MAZE.S gameplay-exit audio cleanup versus hosted PC campaign handoff.

## Source-grounded mismatch and correction

The original `PlayAvP()` return path issues the alarm-clear action, terminates gameplay sound effects and releases the ambient channel, in that order, before MAIN.S builds the ending / Game Over / Hall of Fame. These distinct operations are preserved in recovered Jaguar-readable C. The host `src/platform/pc/pc_main.c` used only `KillAll()` at `campaign_completed:`. In the reconstructed host audio-state manager, `KillAll()` marks voices stopped and signals the backend, but intentionally does **not** clear either `alarm_id` or `ambient_id`. Those identifiers could persist into another title/game cycle. R183 explicitly calls `KillAlar(); KillAll(); KillAmbi();` in the original order before `avp_post_game_frontend()`.

This is a **host lifecycle correction**, not a new effect, an amplification tweak, or a change to the score/mixer. The original `src/game` tree, voice allocation, all music score descriptors, weapon sounds, ambient selection, gameplay, door/corpse persistence, vent/computer fade sequence, character selection, and saved player state remain unchanged. `tests/test_music.c` now verifies the separate CPU handles, required backend callbacks and audio release ordering at end of game.

## Source authority and verification boundary

The private retail 4 MiB `AVP.jag` SHA-256, and decompressed `RDB.TEXT` (99,072 bytes) and `RDB.DTA` (60,248 bytes) image hashes were independently checked against recovered source-image baselines. The **behavioral comparison here is to the recovered original `PlayAvP` C reconstruction** and existing Jaguar sound-state translation, not a fresh opcode-level disassembly trace or BigPEmu listening test. Hash matching proves source bytes; it does not prove all original semantics were perfectly reconstructed.

GCC and Clang strict Release builds passed, as did the focused tests `test_music`, `test_campaign_end`, `test_levels_doors`, `test_frontend_fade`, `test_frontend_renderer`, and `test_mjp` under both compilers. Clang ASan/UBSan of `test_music` passed. The full long-running regression suite and live original-versus-PC playback/listening comparison were not performed for R183; do not infer 100% hardware/audio fidelity.

## Packaging policy

Bundle only current complete source, GCC/Clang Linux binaries with executable permissions, current release notes, verification report, historical R001–R183 addendum and preserved research/credits/licenses. Do not include the user's commercial ROM, extracted game assets, optional wave ROM, saves, private Ghidra project or older ZIP releases.

# R183 Verification — October 22, 2026

| Check | Outcome |
| --- | --- |
| Supplied retail 4 MiB `AVP.jag` SHA256 | MATCH |
| Decompressed `RDB.TEXT` 99,072-byte SHA256 | MATCH |
| Decompressed `RDB.DTA` 60,248-byte SHA256 | MATCH |
| GCC strict Release build | PASS |
| Clang strict Release build | PASS |
| Both compilers: six focused regression suites | PASS |
| Clang AddressSanitizer + UBSan `test_music` | PASS |
| New test: alarm handle, ambient handle, backend callbacks | PASS |
| All 33 original game-owned C files vs R182 | BYTE-IDENTICAL |
| Production changes | `src/platform/pc/pc_main.c` ONLY |
| Full gameplay suite / live campaign completion | NOT RUN |
| Recorded original vs native-PC audio waveform | NOT VERIFIED |
| Complete Jaguar 68000 instruction-level sound-state fidelity | NOT PROVEN |

The full audio/campaign exit code-path source order is checked independently during release packaging, in addition to the focused C-level sound-state regression. No gameplay diagnostics were inserted.

# R183 — ROM-to-PC audio lifecycle crosswalk

| Function or domain | Reconstructed original `MAZE.S` | R182 PC host | R183 PC host |
| --- | --- | --- | --- |
| Alarm shutdown | `ALRM` game-owned alarm release before other sound teardown | `KillAll` only, leaves CPU `alarm_id` intact | `KillAlar()` clears `alarm_id`, restores protected voice range, releases alarm loop |
| Active SFX | `kill_sounds` after alarm release | `KillAll()` calls backend stop-all | Same `KillAll()`, after `KillAlar` |
| Ambient teardown | `kill_ambient` after SFX stop | Implicit backend stop-all, without CPU `ambient_id` reset | `KillAmbi()` clears `ambient_id` and invokes the dedicated ambient stop callback |
| Game-over ending, high-score frontend | `PlayAvP` completes cleanup before `MAIN.S` switches to MJP | Audio-state residues could survive `KillAll` | All three cleanups before existing `avp_post_game_frontend()` |

**What is verified:** original retail ROM image and gzip regions match recovered original bytes, and the readable-C original contains three distinct ordered game-exit operations. Current portable `KillAll` leaves alarm/ambient identifiers; `KillAlar` and `KillAmbi` explicitly clear them. Host exit now invokes these exact existing routines. All game-owned translation units are byte-identical to R182.

**What remains open:** original assembly instruction-level proof for MAZE's final sound calls; hardware DSP voice-release latencies; real-machine listening/trace comparison. Do not describe R183 as closing all original sound fidelity.

**Next ROM-to-PC crosswalk:** confirm level-transitions' audio/ambient handoff, screen/page transitions and Jaguar GPU OP blitter semantics without altering the working behavior until a reproducible mismatch is proven.


---

## R184 — Whole-port fidelity sweep and six startup state corrections

# Alien vs Predator (1994 Atari Jaguar) — PC port R184

**Baseline:** R183, 22 October 2026. **Purpose:** expanded original-ROM-to-PC fidelity audit and combined new-campaign/first-level lifecycle corrections. The source-fidelity work is deliberately grouped rather than released as individual tiny patches.

## Six source-supported PC startup corrections

The reconstructed retail `MAZE.S::InitGame`, `LEVELS.S::LoadLevel`, `MAZE.S::PostFirst` and `MAZE.S::ResetMaze` establish an ordered sequence of initialization operations. The PC host calls these constituent functions directly instead of invoking the single original `PlayAvP` entrypoint. Comparing them revealed the omissions below, now corrected in **one** host file, `src/platform/pc/pc_main.c`:

1. **Double-buffer reset:** `InitDblBufs()` runs for title-created and developer-created campaigns before level initialization, resetting the 68000 screen selector to the first screen rather than inheriting the previous campaign's selected page.
2. **Whole-campaign sprites:** `InitSprites()` is restored after the initial level choice and before player/AMP creation, clearing old expanded sprite pointers.
3. **First-level sprite reset:** `ResetSprites()` runs after `ResetScale()` and before the initial `SetStart()`, as in the original `LoadLevel` sequence. This differs from `InitSprites` and is not redundant in a backend with distinct callbacks.
4. **Facehugger state:** `hug_init()` restores `hug_recov`, `hug_throw` and `unstick_dir` to their original `ResetMaze` values on fresh campaign entry.
5. **Alien bite-view offset:** `alien_bite=0` is restored on fresh campaign entry by the same original `ResetMaze` path.
6. **First-person weapon / HUD startup ordering:** Move existing `Init1stOvers()` and `InitHUDPal()` to the position after first-level `restore_level()` and `ResetPlayer()` but before the saved-game pointer is cleared. This follows the original `PostFirst::InitScrOverlays` timing while keeping the hosted init callbacks and weapon save restoration intact.

These operations use existing reconstructed Jaguar routines. No replacement gameplay rules, camera scales, collision changes, synth timbres, textures, or guessed fades are introduced. The 33 original-derived `src/game` files and all other existing production files are byte-identical to R183. Changed files are the PC host, existing test runner, and a new isolated CPU reset-primitive regression.

## Scope, confidence, and remaining work

The complete 4 MiB retail ROM and both embedded gzip streams match the independently recovered byte hashes. The six changes are grounded in **original 68000 readable-C control-flow reconstruction**, not fresh cycle-accurate instruction tracing or a live Jaguar capture. The first-level startup sequence is checked directly in the host source. The new C regression exercises original `InitSprites`, `ResetSprites`, `InitDblBufs` including second-buffer reset, and `hug_init`; the full interactive campaign entry remains user-visible playtesting work.

In the broad subsystem sweep, prior corrections for corpse persistence, door cache reset on new campaign, intro and ending presentation, vent/terminal fade ordering, sound exit cleanup, terminal input and sprite/HUD pixel regression coverage were retained unchanged. Areas with partial or emulated hardware (Jaguar OP/TOM raster, GPU scaling/brush composition, JERRY/FullSynth waveform parity, AI/doorway rare cases, credits, and cinematic transition microcode) remain **not certified 1:1**. See `docs/R184_WHOLE_PORT_ROM_TO_PC_FIDELITY_SWEEP.md` for classifications and specific follow-up targets. Do not turn the ledger into speculative production patches.

## Build and regression evidence

- Strict Linux **GCC and Clang Release** builds: PASS.
- Broad GCC and Clang game/audio/rendering/terminal/frontend/input suites: PASS for completed groups; each excludes `test_amp_passage_geometry`, `test_amp_projectile`, and `test_sprite_column_cache`, which have historically high execution cost. The later GCC and Clang tests were executed separately after the long-running combined runners reached the environment limit. No pass is claimed for those three excluded tests in R184.
- New original reset-primitive test: GCC and Clang PASS, plus GCC and Clang AddressSanitizer + UBSan PASS.
- Native ROM startup (GCC/Xvfb): original 15 maze records/74 panel resources loaded and retail title reached. Intentionally stopped by 8-second external `timeout`; the logged signal 15 is expected, **not** a successful interactive campaign/duct test.
- Original `src/game` integrity: all 33 files SHA-256-identical to R183.
- Full interactive three-campaign gameplay replay, cycle-exact Jaguar GPU/DSP compare, and runtime validation of first-level buffer/frame output: NOT performed.

## Packaging policy

Preserve complete current source and historical addendum, both Linux executables mode 0755, latest notes/verification, attribution/licenses and ROM/ASM research. Exclude the commercial ROM, game artwork/audio dumps, saves, private Ghidra databases, optional copyrighted Jaguar wave ROM, older release ZIPs, and temporary build/test binaries.

# R184 Verification — October 22, 2026

| Evidence/check | Outcome |
| --- | --- |
| Retail 4 MiB `AVP.jag` checksum | MATCH (`b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`) |
| RDB.TEXT decompressed 99,072-byte checksum | MATCH |
| RDB.DTA decompressed 60,248-byte checksum | MATCH |
| Strict GCC Release build | PASS |
| Strict Clang Release build | PASS |
| Original sprite+double-buffer+facehugger reset C test, GCC/Clang | PASS |
| Original reset C test, GCC ASan + UBSan | PASS |
| Original reset C test, Clang ASan + UBSan | PASS |
| Broad GCC suite before expensive runner tail | PASS up to `test_marine_run_facing` |
| Broad GCC suite remaining cases (separate invocation) | PASS |
| Broad Clang suite complete excluding three heavy cases | PASS (split rerun of later cases also PASS) |
| Three heavy tests: `test_amp_passage_geometry`, `test_amp_projectile`, `test_sprite_column_cache` | EXCLUDED, NOT VERIFIED in R184 |
| Live GCC/Xvfb original-ROM frontend startup | REACHED TITLE; externally stopped after 8 seconds |
| 33 game source files versus R183 | SHA-256 IDENTICAL |
| Only production source edit | `src/platform/pc/pc_main.c` |
| Jaguar CPU InitGame/LoadLevel/PostFirst/ResetMaze mapping | SOURCE-CONFIRMED; original binary hash-confirmed, not exhaustive opcode/behavioral proof |
| Full campaign playthrough, live fade timing, pixel/cycle-exact TOM/JERRY compare | NOT RUN |

A broad-script timeout is not interpreted as a test failure or successful complete suite. The remaining cases were run separately, and the three known very long cases are explicitly excluded. No product instrumentation/diagnostics were introduced.

# R184 — Full-port original Jaguar ROM versus PC lifecycle & hardware fidelity ledger

## Basis of audit

Verified user-owned retail ROM `AVP.jag`, SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`. Stream at offset `$3804` inflates to 99,072 bytes (RDB.TEXT SHA-256 `c8c8de5b3723c56070ec9b6195e8d191101071c3d9e2b9de90b9bd400cdf4b53`); stream at `$E840` inflates to 60,248 bytes (RDB.DTA SHA-256 `772745e9d429bce8efe884bc66461e754372e9cc22563dd50bd1268ab29bb8ba`). These confirm an authoritative CPU/data byte baseline, **not** correctness of every higher-level C reconstruction. GPU/DSP and OP behavior is a separate hardware domain.

## Original first-campaign call sequence versus PC

| Phase | Original reconstructed 68000 sequence | Hosted R183 behavior | R184 disposition |
| --- | --- | --- | --- |
| `InitGame`: display buffers | `InitDblBufs` before `InitLevels` | Missing on fresh campaign | RESTORED for title and developer new game |
| `InitGame`: initial level | `InitLevels` | Called for title entry; safe developer entry differs intentionally | UNCHANGED |
| `InitGame`: global sprites | `InitSprites` | Missing | RESTORED |
| `InitGame`: player/AMP/terminal | `InitPlayer`, AMP GPU-list addresses, `InitAMPs`, `InitComp` | Functions already called, hardware pointers retained as backend seams | NO speculative hardware-pointer change |
| `LoadLevel`: scaling / resource transfer | `ResetScale`, `TransMaze`/`GetPanels` | PC decoded-mesh and resource bind followed by ResetScale | RETAIN current resource architecture |
| `LoadLevel`: sprite expansion | `ResetSprites` | Missing at first level only; subsequent levels already call it | RESTORED at first level |
| `LoadLevel`: player placement | `SetStart`, `restore_level`, clear transient cocoon position, spawn cleanup, `ResetPlayer` | Existing steps present | UNCHANGED, verified order |
| `PostFirst`: first-person overlay | `InitScrOverlays` after LoadLevel, then screen/list/fade | `Init1stOvers` and `InitHUDPal` happened before LoadLevel finished | MOVED after ResetPlayer, before clearing `savegame`; no duplicate `InitHUD` |
| `PostFirst`: display/fade | `ScreenOff`, `SetMazeList`, `FadeUp` | Already present | PRESERVED |
| `load_complete`: level sound / cocoon state | release `levfx_ID`, alarm (when appropriate), clear `use_cocoon` | Previously established for travel; `InitDoors` already resets initial handle | No redundant reset added |
| `ResetMaze`: facehugger | `hug_init` | Missing at initial hosted campaign entry | RESTORED |
| `ResetMaze`: automap and GPU | `ResetMap`, `ResetMGPU` | Existing host paths | PRESERVED |
| `ResetMaze`: bite view | `alien_bite=0` | Missing on fresh campaign | RESTORED |
| `ResetMaze`: ambient | `Ambient()` | Existing single voice allocation | PRESERVED without duplicate sound |

## Broader subsystems reviewed / preservation decisions

| Area | Source surface | Current disposition | Proof gap / next useful evidence |
| --- | --- | --- | --- |
| Doors and level access | `doors.c`, `levels.c`, PC maze-cache reset | R178 ROM-backed fresh-campaign door restoration retained | Full interactive reopen/revisit across 15 levels, exact door-panel OP raster |
| Enemy corpses / persistence | `amp.c::ram_save`, `rebuild_level`, `KillBastards` | R171 dead-AMP retention retained | Verify every template/entry-square exception with Jaguar play capture |
| Cocoon / Alien revival | `hud.c`, `amp.c`, `mazescrn.c` | C regressions retained; no new rules | Complete regular Alien playthrough and original animations |
| Enemy AI navigation | `amp.c`, `collision.c` | Existing width-aware collision and pursuit preserved | Rare door/archway and Queen boundary hardware comparison |
| Projectile/collision | `collision.c`, `amp.c` | Unchanged | Very expensive geometry/projectile regressions excluded in R184 |
| Terminals / computers | `computer.c`, `font.c`, PC runtime bridge | Input/typewriter/overlay regressions passed | Live exit/enter fade and original GPU text composition |
| HUD and automap | `hud.c`, `hud_message.c`, GPU HUD and tracker | Existing tests passed | Jaguar native OP final-surface compare at every resolution |
| Pause presentation | `mazescrn.c::DoPause`, video frontend | R178 current-frame host capture retained | Real high-resolution overlay/playtest |
| Quickstate + EEPROM | `savegame.c`, `pc_quickstate.c`, `eeprom.c` | Cross-level save tests passed; new campaign retains saved-data consumption | Live cross-process save and repeated campaign cycle |
| Frontend title / text | `mjp.c`, `frontend_renderer.c` | ROM-derived fonts and title assets retained | Exact title state GPU/OP composition still partly host approximated |
| Selected portrait and loading | `mjp.c::Do_Selec`, PC presentation | R172–R174 timings and gates retained | Remaining crossfade/OP pixel and loading-delay implementation from GPU program |
| Game Over/High Scores | `mjp.c::Do_Lose`, `Do_Fame`, GPU frontend | R175–R180 corrections retained | Original fade/scroll microcode; exact score glyph appearance at all phases |
| Credits/attract | `mjp.c` and host renderer | Functionality retained; credit pages are host-authored, not original reconstruction | Original credit OP/timing and text resources |
| Duct/terminal fade | `maze.c::PlayAvP`, `pc_main.c` | R182 source-order correction retained; terminal pre-entry wait retained | True interrupt-driven overlap and TOM fade ramp versus retail hardware |
| Gameplay timing | `maze.c`, `pc_main.c` | Original 10 Hz game state; host 60 Hz redraw/presentation | Native VBlank/VC synchronization, especially frame skipping |
| Jaguar TOM GPU | `src/jaguar/avp_gpu/` | CPU/GPU host replacements; major pixel regressions passed | Original RISC program instruction/OP output exactness not established |
| Jaguar JERRY audio | `music.c`, `fullsynth_host.c`, PC audio | Existing priority, loop, ambient fixes preserved | Actual FullSynth wavetable/program/voice matching, no guessed gain |
| Music exit lifecycle | `maze.c`, `pc_main.c` | R183 KillAlar/KillAll/KillAmbi preserved | DSP stop/unloop latency on genuine hardware |
| Frontend controls | `pc_video_x11.c`, `pc_runtime.c` | Rebindable Jaguar-like menu controls retained | Hardware controller scan semantics and UI comparison |
| Host Windows output | `src/platform/pc` Windows variants | Original sources preserved, native Linux compilers pass | Windows build/run not verified this pass |
| Attribution/packaging | LICENSE, CREDITS, third-party notices | Preserved; no commercial ROM distributed | Respect original rights and third-party licenses |

## Deliberately not changed

No arbitrary audio gain or waveform approximation, no speculative AI or new collision model, no forced credits animation, no recreated copyrighted assets, no gameplay diagnostic instrumentation, and no alteration to the working ROM resource layout. `InitHUD` already runs in `InitPlayer`; do not add an unverified second call merely to mimic the name of `StdHUD`, which could disturb restored cocoon state. GPU callback identities that intentionally map to hosted renderer seams are not claimed to be exact Jaguar GPU execution.

## Test extent

Both GCC and Clang strict native Linux builds PASS. Broad source-level suites ran via a combined runner and smaller follow-up runners; all completed groups PASS. Three very slow tests were excluded (`test_amp_passage_geometry`, `test_amp_projectile`, `test_sprite_column_cache`). GCC and Clang ASan/UBSan of the new initial-state reset test PASS. The user's ROM reached the retail frontend under Xvfb; this does not exercise all modified campaign-entry paths or prove runtime visual parity. See `R184_VERIFICATION.md` for precise boundaries.


---

## R185 — GPU snapshot, original swap, and PC terminal/frame ordering

# Alien vs Predator (1994 Atari Jaguar) — PC port R185

**Baseline:** R184, October 22, 2026. **Scope:** Full original Jaguar ROM-to-PC gameplay-frame and terminal-lifecycle sweep, retaining all prior systems.

## Three source-backed PC orchestration corrections

**1. Restore original NextFrame GPU-facing state snapshot.** The recovered retail `MAZE.S::NextFrame` publishes `gpu_xpos`, `gpu_ypos`, `gpu_angle`, the AMP and GPU resource pointers, and the view sine/cosine snapshot **before** running `UpdatePlayer`. It also applies `alien_bite` only to the GPU-facing x/y snapshot; it does not move the player. R184's PC simulation tick computed `sin_ang/cos_ang` but never set any of those GPU-facing fields, which could remain at stale initialization values. R185 restores the original assignments, with precisely the source's conditional Alien bite displacement. Modern host interpolation remains unchanged.

**2. Restore `SwapScreens()` between `PreFrame()` and `PostFrame()`.** Original `NextFrame` calls these three in this order, updating CPU-visible `screen_flip` and `build_screen` every gameplay tick. R184 omitted `SwapScreens()` completely; it only reset the double-buffer state on campaign entry (R184). R185 invokes the existing function in the original slot. The hosted OP `swap_screens` backend remains a no-op by design; we do not invent hardware swaps or modify the original assembly-derived code.

**3. Restore computer-entry timing relative to the full gameplay frame.** Original `PlayAvP` calls `NextFrame` (including `UpdateAMPs`, death/ending processing, overlays, buffer swap and `DoPause`) and *then* checks `comp_panel` and invokes `Computer()`. R184 opened the computer immediately after `UpdatePlayer`, then ran enemy/HUD/death updates after the computer session returned. R185 moves only the PC `comp_panel` bridge to after the frame completion and before level transitions, retaining the existing source-proven terminal FadeDown, input and computer logic. `launch_flag` completion also occurs after the existing full frame.

Only `src/platform/pc/pc_main.c` changes in production. **All 33 original `src/game` files are byte-identical to R184.** No ROM, extra game art or wave ROM is bundled; no testing instrumentation is inserted into production.

## Verification and limitations

- Original user-owned 4 MiB `AVP.jag` and both gzip sections `$3804`/`$E840`: **SHA-256 MATCH**.
- GCC and Clang strict Release builds: **PASS**.
- `tests/test_pc_gameplay_host_order.py` source-contract regression: **PASS on R185**, confirmed **FAIL on unchanged R184** because the GPU snapshot was missing. The regression locks the original CPU order, ensures exactly one `SwapScreens()`, preserves Alien view-only offset, and places the computer bridge after `DoPause()`.
- GCC and Clang focused campaign-restart, campaign-ending, music, levels/doors, MJP, frontend renderer/fade, savegame, terminal-roundtrip, and quickstate tests: **PASS** (20 total).
- GCC and Clang broad suites (excluding three historical very expensive cases): **PASS**.
- GCC and Clang original-ROM Xvfb startup smoke: **PASS through title/frontend resource loading**, including detection of all 15 retail mazes, 74 decoded JagPEG panel textures and FullSynth mixer initialization. Both unattended runs were intentionally terminated by `timeout` (signal 15); they **did not** enter a campaign or test the fixed terminal ordering.
- The three historical slow checks (`test_amp_passage_geometry`, `test_amp_projectile`, `test_sprite_column_cache`) and a live multi-campaign Jaguar comparison were not run. The snapshot and frame ordering match the recovered CPU C, not proven instruction-by-instruction or GPU-cycle parity.

## Next high-value ROM comparisons

Jaguar TOM Object Processor GPU list/fade timing, terminal/pause overlay interleaving, full JERRY FullSynth voice wave/percussion match, remaining source-derived end-game animation handoffs, and hard doorway AI path selection remain open. Preserve original AI/game behavior; do not claim full 1:1 emulation from these CPU fixes.

# R185 verification — October 22, 2026

| Check | Result |
| --- | --- |
| Original 4 MiB ROM + 2 decompressed 68000 streams SHA-256 | MATCH |
| GCC strict Release (`avp_pc`) | PASS |
| Clang strict Release (`avp_pc`) | PASS |
| PC gameplay source-order regression R185 | PASS |
| R185 regression against unchanged R184 main loop | EXPECTED FAIL |
| 10 focused C tests GCC | PASS |
| 10 focused C tests Clang | PASS |
| GCC broad suite excluding 3 historical slow tests | PASS |
| Clang broad suite excluding 3 historical slow tests | PASS |
| GCC/Clang retail-ROM frontend startup under Xvfb | PASS through title/frontend; externally terminated |
| `src/game` files byte-identical to R184 | 33/33 |
| Three very expensive geometry/projectile/sprite-cache tests | NOT RUN |
| Full actual-ROM three-campaign interactive playthrough | NOT RUN |
| Exact original GPU/DSP instruction-level equivalence | NOT PROVEN |

The focused tests cover campaign startup, endings, door persistence, music, MJP frontend, fades, savegame, terminal roundtrip and cross-level quickstates. Xvfb smoke verified both executable frontends initialize and load the retail ROM, not that an actual game was reached. The test of the host's source-level sequencing is explicitly a source-contract regression, **not a substitute for an interactive actual-game terminal or Alien bite visual test**.

# R185 — original CPU-frame source crosswalk and continuing hardware-fidelity ledger

## Authoritative identity

User-owned Jaguar retail ROM `AVP.jag`: 4,194,304 bytes, SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`. Original 68000 `RDB.TEXT` gzip stream at `$3804` is 99,072 bytes, SHA-256 `c8c8de5b3723c56070ec9b6195e8d191101071c3d9e2b9de90b9bd400cdf4b53`. `RDB.DTA` at `$E840` is 60,248 bytes, SHA-256 `772745e9d429bce8efe884bc66461e754372e9cc22563dd50bd1268ab29bb8ba`. These prove original executable/data bytes, not every reconstructed C function's semantics.

## Original `MAZE.S::NextFrame` versus PC R184/R185

| Original CPU event (source order) | PC R184 | R185 |
| --- | --- | --- |
| Snapshot x/y/angle + AMP/GMP/creature pointers before update | Omitted | RESTORED |
| Snapshot view sine/cosine | Only live sine/cosine set | RESTORED |
| Alien bite moves GPU view snapshot, never physical x/y | Omitted GPU view offset | RESTORED |
| GPU screen dispatch | Separate PC renderer replacing Jaguar GPU | UNCHANGED host renderer |
| `UpdatePlayer()` | Called | PRESERVED |
| `UpdateAMPs()` | Called, but after Computer() on terminal tick | RESTORED ordering |
| Clamp negative energy and call `Process_EndGame()` | Called, but after Computer() on terminal tick | RESTORED ordering |
| `PreFrame()` | Called | PRESERVED |
| `SwapScreens()` | Missing | RESTORED between Pre/Post |
| `PostFrame()` | Called | PRESERVED |
| `DoPause()` | Called | PRESERVED before Computer() |
| `PlayAvP` tests `comp_panel` after NextFrame | Terminal entered immediately after UpdatePlayer | RESTORED |
| `PlayAvP` tests `new_level` after Computer | Correct host staging | PRESERVED |

## Wider review (not all items are completed)

| Subsystem | Status in this revision | Remaining non-proven hardware/runtime boundary |
| --- | --- | --- |
| Campaign restarts | R184 resets retained; GCC/Clang focused tests pass | Interactive save/restore gameplay sequence |
| Doors and normal level travel | R178 reset and R182 vent ordering retained | Full 15-level live door/airlock comparisons |
| AMPs and enemy persistence | Original-derived source untouched; baseline tests pass | Doorway/Queen/rare path geometry and heavy AMP tests |
| Alien cocoon and bite | Bite GPU snapshot restored | Hardware-specific bite visual effect and full Alien campaign |
| Gameplay frame/double buffer | Snapshot, one swap, computer-entry order corrected | Real TOM Object Processor buffer display parity |
| Terminals / keyboard | Existing terminal input/fade path retained | Real gameplay entry/exit video comparison |
| Death/ending | End-of-frame cleanup/exit sequencing retained | Original ending per-species rendered timing |
| High Scores | ROM glyph and scroll fixes retained | True GPU scrolling microcode, frame-by-frame parity |
| Title/character selection | Existing R170–R180 presentation fixes retained | GPU portrait zoom and credits still partially approximated |
| HUD/automap/pause | Existing tests and pause snapshot retained | Exact native OP layers, high-res dynamic scale |
| Music/SFX | R183 audio cleanup preserved | JERRY sample timing, wave table and DSP behavior |
| Voice/unloop allocation | Original CPU music source untouched | Stop/unloop effect tails under real DSP |
| Quicksaves/EEPROM | Focused tests pass | Cross-process/host endianness and actual restored video frame |
| Sprite/CRY draw pipeline | Previous parity checks retained | Native Jaguar pixel-centre/raster edge traces |
| Input and timing | Existing 10Hz CPU / 60Hz presentation | 68000 VSync and GPU timing/catch-up fidelity |
| Windows platform | No changes | No new Windows-native tests |
| Packaging and rights | Credits/licenses preserved; external ROM required | No private commercial asset distribution |

## Scope control

Do not confuse ROM stream matches with GPU/DSP execution certification. This pass changes no `src/game` files and adds no new game mechanics, artificial animation easing, diagnostic production patches, music boost, or game assets. Original code is the primary behavioral reference. Full CPU sequencing now conforms more closely to the recovered Jaguar code; original Jaguar TIM/OP peripheral effects still require separate validation.


---

## R186 — TOM title/selection RGB16 precision and OP pause-list replacement

# Alien vs Predator (1994 Atari Jaguar) — PC port R186

**Baseline:** R185 (RE #19). **Scope:** Multi-path TOM Object Processor pixel and pause-list lifecycle sweep.

## Three targeted fixes

1. **Title scaled Object Processor sprites use RGB16 output precision.** The original Jaguar 16-bit OP line buffer does not retain the low RGB888 bits from the PC's JagPEG intermediate. `frontend_blit_title_sprite` previously tested RGB16 transparency but wrote unquantized decoded 24-bit colors in the fully visible sprite. It now packs and unpacks the same RGB16 pixel as its transparency/OP description. The original title asset choice, dimensions, motion and host-only reveal curve remain unchanged. The `reveal<16` branch is left as it was because its precise GPU blend hasn't been reconstructed; it is not used by the existing title call sites.

2. **Character carousel scaled OP objects use RGB16 output precision.** The SCBITOBJ presenter previously stored host RGB888 source texels in the final framebuffer, while the adjacent SGCF GPU CROSS handler already quantized to RGB16. It now stores the same RGB16-quantized value throughout the regular carousel. Original 3.5 fixed-point sampling, pose/scale tracks, cropping, timing and original character selection/gameplay are unchanged.

3. **Fresh MAZESCRN display lists clear retained pause/SaveOvers state.** Original `SetMazeList()` (`SML0`) and `RestoreMazeList()` (`RML0`) replace the OP refresh list and reset the source CPU pause state. The host `avp_jaguar_pause_op_event` previously ignored those list events, potentially retaining an active PAUSED overlay, cursor or old frame snapshot after the display-list handoff. It now disables the old pause branch and releases its stale saved picture while preserving all ROM-loaded pause brushes and palettes.

## Deliberately deferred after direct ROM inspection

The actual ROM's JagPEG compressed dimensions are FILES 205: **96×40**, FILES 207: **320×80**, FILES 208: **320×280**. The recovered `MJP::Make_TLi` builds *logical* scaled/overlay OP objects of widths 320 and heights 110/82, and `Update`/`Update2` update their scale phrases. Those authoring dimensions do not simply match all stored image dimensions. Replacing the present host title-geometry sampling with a trivial `floor(n*32/scale)` lookup directly into the compressed images **would be unsupported** until the original GPU/JagPEG destination buffer and OP memory phrase identities are reconstructed. No such guessed geometry replacement is in R186.

The Atari Jaguar SCBITOBJ uses 3.5 fixed-point HSCALE/VSCALE and TRANSPARENT/DEPTH semantics. We did not claim a cycle-accurate GPU/OP implementation or exact visual parity based only on decoded resources.

## Verification

- GCC and Clang strict Release builds: PASS.
- GCC and Clang full broad regression runners excluding the same three historically expensive tests (`test_amp_passage_geometry`, `test_amp_projectile`, `test_sprite_column_cache`): PASS.
- GCC and Clang focused new OP/front-end raster regressions: PASS.
- Both revised tests against unchanged R185 production code: expected FAIL (RGB16 output and stale pause state, respectively).
- GCC and Clang focused OP/frontend UBSan: PASS.
- Original ROM and decompressed RDB.TEXT/RDB.DTA hashes: MATCH.
- GCC and Clang original-ROM/Xvfb frontend startup: initialized resources and frontend successfully, then externally terminated at ten seconds; **not a gameplay/OP visual parity test**.
- All 33 original `src/game` files: byte-for-byte unchanged from R185.
- No full playable campaign runs, Jaguar hardware capture comparison, title image-buffer reconstruction, or exhaustive GPU/DSP verification performed.

## Rights and distribution

Distribute complete current C/C++ source, dual x86-64 Linux builds (mode 0755), credits/licenses, the historical R001–R186 addendum, preserved research and current verification. No commercial ROM, extracted proprietary assets, third-party wave ROM, private Ghidra database, prior binary release ZIPs, or user save files.

# R186 verification — October 23, 2026

| Check | Status |
| --- | --- |
| Retail 4 MiB ROM SHA-256 | MATCH |
| Original RDB.TEXT 99,072 bytes SHA-256 | MATCH |
| Original RDB.DTA 60,248 bytes SHA-256 | MATCH |
| GCC strict native Release build | PASS |
| Clang strict native Release build | PASS |
| GCC broad regression (3 heavy exclusions) | PASS |
| Clang broad regression (3 heavy exclusions) | PASS |
| GCC/Clang OP RGB16 + pause raster tests | PASS |
| Revised tests against unchanged R185 | EXPECTED FAIL, both test families |
| GCC/Clang frontend + OP UBSan | PASS |
| GCC/Clang Xvfb startup with original ROM | PASS to frontend initialization; timed external SIGTERM |
| All 33 `src/game` files compared with R185 | IDENTICAL |
| Full gameplay/three-campaign interactive run | NOT RUN |
| Three historically expensive AMP/sprite-cache tests | NOT RUN |
| TOM OP cycle-accurate or original-video pixel parity | NOT PROVEN |

The video smoke run does not reach gameplay; external SIGTERM recorded at timeout is expected. New test code lives only in normal test files, with no production diagnostic patches.

# R186 — TOM Object Processor versus PC full-sweep audit

## ROM origin and verified data identity

Original `AVP.jag`: 4,194,304 bytes, SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`. Executable stream at `$3804`: 99,072 bytes, SHA-256 `c8c8de5b3723c56070ec9b6195e8d191101071c3d9e2b9de90b9bd400cdf4b53`. Authored data at `$E840`: 60,248 bytes, SHA-256 `772745e9d429bce8efe884bc66461e754372e9cc22563dd50bd1268ab29bb8ba`. These prove the exact ROM/source binary sections, **not** full 68000/gameplay equivalence.

The ROM's FILES JagPEG header (version 1 with 8-pixel block columns/rows) gives these objective, directly extracted dimensions:

| FILES item | Payload | Decoded raster | MJP binding |
| --- | --- | --- | --- |
| 205 | JP80 | 96×40 | TITLE role 5 |
| 207 | JP80 | 320×80 | TITLE role 1 |
| 208 | JP80 | 320×280 | TITLE role 0 |

Original recovered `src/game/mjp.c::Make_TLi()` builds two **320-pixel logical width** scaled objects with source `Ob_Height` values 110 and 82. `Update()` modifies object slot 2's scale, `Update2()` modifies slot 4's. The host's present decoded-image-to-screen mapping remains approximated; these dimensions alone do not identify the exact buffer/overlay addresses for both title object sources. Do not extrapolate a direct image-sampling algorithm merely from the compression headers.

## Source-backed pixel fixes

`src/jaguar/avp_gpu/frontend_renderer.c`: the COLOR source of the title SCBITOBJ and the character carousel is RGB16 in the Object Processor's output path. Previously the transparency test used 16-bit packed zero while the visible title source was written as the decoder's 24-bit original (`0xf02819` rather than `0xf02818` in the selected synthetic fixture); the character-selection SCBITOBJ displayed arbitrary 8-bit component low bits but the SGCF cross handler already quantized to RGB16. Both now use the same RGB16 packing and unpacking helper, with unmodified object ordering, sample indices and phase state.

## Source-backed OP lifecycle fix

`src/game/mazescrn.c::SetMazeList()` resets CPU `in_pause` and sends `SML0` before installing a new maze display list. `RestoreMazeList()` sends `RML0` when replacing the current list. Hosted `src/jaguar/hw/object_processor.c` already handled pause PSVO/PRVO/PLNK but ignored SML0/RML0; consequently a previous pause branch and saved frame could remain attached to the new list. R186 resets the pause OP's active/menu/cursor/saved-picture state at these two list-reset events, preserving decoded artwork/palette ownership and the actual `DoPause` input logic.

## Verification limitations / next work

- The OP's full Jaguar phrase parsing, background/framebuffer selection, title picture memory layout and per-line scaling remain unverified; do not label the limited RGB16 corrections as full pixel-parity reconstruction.
- Hardware-vs-PC direct recordings are needed for title expansion and full character-selection GPU CROSS geometry, pause and computer final composition, and frontend transition timing.
- Existing JERRY wave/synthesis exactness and hard doorway AI geometry remain separately open; no speculative DSP/collision modifications in this pass.
- Original-derived `src/game` bytes are unchanged; all 33 files match R185.
- GCC/Clang strict release, both broad regression subsets, both test-family expected failures versus R185, UBSan and ROM identity verification passed. The original ROM Xvfb smoke initialized frontend resources but did not exercise a 3D game.


---

## R187 — TOM title/CREDITS base-object source clipping

# Alien vs Predator (1994 Atari Jaguar) — PC port R187

**Baseline:** R186 (RE #19). **Date:** October 23, 2026. **Scope:** Original title Object Processor background aperture and companion Credits backdrop.

## What changed

The retail ROM contains FILES 208 as a **320×280** JagPEG raster. The original `MJP::Make_TLi()` installs its 320-wide, 280-high unscaled bitmap object at `Zero_Line`, the start of the original frontend's display list. The native PC frontend uses a 320×240 visible surface, so this object is clipped at the bottom; there is no original source-side vertical centering. R186 instead cropped 20 source lines at the top and 20 at the bottom, shifting the background art relative to independently moving ALIEN and PREDATOR objects, menu text, and legal notice.

`src/jaguar/avp_gpu/frontend_renderer.c` now displays the **top 240 source lines** when the **TITLE** background is specifically FILES 208's 320×280 image. The hosted **CREDITS** mode, which reuses the title background, uses the same source origin. All other frontend pictures keep their existing geometry. This edit changes neither title sprite scaling nor the still-unverified GPU CROSS geometry; it is not an attempt to guess the original decompress-to-object buffers.

The source was compared with the user's BigPEmu recording `2026-10-21 15-37-18.mp4`: masked areas of the settled title picture favored source-line offset 0 over offset 20. This is supporting visual evidence, **not** a pixel-identical original output reconstruction or an all-phase video A/B certification.

`tests/test_frontend_renderer.c` checks the top and near-bottom sampled source rows for TITLE and the source origin for the CREDITS base. The test **fails on unchanged R186** at the title top-row assertion and passes on R187 under GCC and Clang. No original `src/game` files are modified.

## Scope and boundaries

- Exact 4 MiB retail cartridge SHA-256: `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`.
- Recovered RDB.TEXT (99,072 bytes) and RDB.DTA (60,248 bytes) identities remain established in the R182–R186 crosswalk and were not altered.
- **Still unverified:** original title image-buffer construction for scaled FILES 205/207, GPU CROSS scanline behavior, credits authored OP scroll, original title legal glyph layout, exact pause/computer OP compositing, and JERRY waveform accuracy. Those were deliberately not rewritten without original hardware evidence.
- Both strict GCC/Clang Linux Release builds and broad test suites excluding the historical three expensive tests pass. GCC/Clang frontend UBSan passes. Both retail-ROM/Xvfb startup checks reach the frontend before an external eight-second SIGTERM. Neither is a gameplay or pixel-level original-hardware comparison.
- Complete current source, both Linux executables mode 0755, research, licenses/credits and cumulative R001–R187 addendum only. **No ROM, extracted assets, recording, older release archives, Ghidra databases, or saves** are bundled.

# R187 verification — October 23, 2026

| Check | Outcome |
| --- | --- |
| Original commercial 4 MiB ROM SHA-256 | MATCH |
| FILES 208 extracted dimensions and decoded source image | 320×280, JP80 |
| TITLE/ CREDITS top-of-source aperture test | PASS, GCC + Clang |
| New regression against unchanged R186 frontend renderer | EXPECTED FAILURE at first title top-row assertion |
| GCC strict Release build | PASS |
| Clang strict Release build | PASS |
| GCC broad suite (three heavy exclusions) | PASS |
| Clang broad suite (three heavy exclusions) | PASS |
| GCC frontend undefined-behavior sanitizer | PASS |
| Clang frontend undefined-behavior sanitizer | PASS |
| GCC original ROM Xvfb startup | Reached retail frontend; external 8s timeout |
| Clang original ROM Xvfb startup | Reached retail frontend; external 8s timeout |
| 33 original-derived src/game files vs R186 | BYTE-IDENTICAL |
| Three long-running heavy tests | NOT RUN |
| Complete campaign gameplay / 1:1 OP frame comparison | NOT RUN / NOT PROVEN |

No diagnostic instrumentation was added to the executable. Test programs check normal presentation behavior only.

# R187 — Original Jaguar TOM title-background aperture crosswalk

## Retail source versus host

1. **ROM resource:** `AVP.jag` (verified canonical 4 MiB, SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`); tagged FILES 208 is `JP80` and directly decodes to 320×280.
2. **Retail 68000/object phrase:** `src/game/mjp.c::Make_TLi()` reconstructs the title base at `Ob_Pos_Y=Zero_Line, Ob_Width=320, Ob_Height=0x118 (280), Ob_Trans=0`, with an unscaled Object Processor phrase. The PC's `InitMJP()` makes the 320×240 display, with the Y origin at zero. The displayed raster therefore begins with source row zero and is clipped by the display height.
3. **R186 PC deviation:** `src/jaguar/avp_gpu/frontend_renderer.c::frontend_blit_image()` selected logical height 240 but initialized `crop_y=(280-240)/2=20`. This was generic host centering not present in the recovered TITLE bitmap object's geometry.
4. **R187 correction:** Only TITLE and the CREDITS title-background reuse are explicitly rendered with top-origin clipping when the source is 320×280. All other frontend mode images and animations remain unchanged.
5. **Original gameplay data:** All original-derived `src/game` files are byte-identical to R186. No source-authored sprite pose, pause state, frame timing, menus, audio, level transitions, or gameplay rules changed.

## Independent video comparison

The settled-title frame from the user's October 21 BigPEmu video shows the title's background art behind the logo and independent sprites. Extracting FILES 208 and comparing multiple source Y offsets in unaffected picture regions favored offset **0** (as opposed to the old offset 20); capture scaling/color decoding and independent objects prevent claiming an exact pixel-by-pixel certification.

## Additional audited paths deliberately left unchanged

| Subsystem | Finding | Why not modified |
| --- | --- | --- |
| Title FILES 205 and 207 | Decoded 96×40 and 320×80; logical MJP objects are 320-wide with 110/82-height phrases | Original decompress-to-object destination memory and per-line SCBITOBJ sampling still need recovery |
| Title Update/Update2 | CPU integer phase formulas present | No ROM-proven replacement for existing GPU scaled-picture mapping |
| Character selection SGCF | First-frame OP handoff is corrected in R174; subsequent 50-tick approach uses host interpolation | Requires original GPU CROSS microcode reconstruction |
| Hall of Fame | Existing fade and 3-native-pixel/VBlank score animation retained | Already measured from user footage; no conflicting original instruction trace found |
| CREDITS | Background aperture corrected in R187; host text scrolling remains approximate | Do not invent original credits OP control microcode |
| Pause and terminal OP | R186 SML0/RML0 pause-list cleanup remains | Need original line buffer/object phrase comparison for full composition |
| JERRY / FullSynth | Existing host synthesizer not modified | Original DSP trace and waveform tables remain incomplete |
| AI / collision | No changes | No fresh source-supported defect established in this graphics-scoped pass |

## Test and rights boundary

See `R187_VERIFICATION.md`. Do not describe the completed regression as a complete Jaguar hardware emulator, cycle-accurate title rendering, or an interactive campaign playthrough. Only original player-provided `AVP.jag` is used locally; it is excluded from distributed artifacts, along with extracted art and recorded footage.


## R188 — October 23, 2026 — Combined cheats, Facehugger audio and title RGB16 pass

**Base:** R187. The in-progress R188 title fidelity work was retained: unscaled Jaguar FILES 208 title background and Credits image are now passed through the existing Jaguar RGB16 output quantizer, rather than leaving the fully revealed image in decoded RGB888. Source-row/crop behavior from R187 is preserved. The actual Jaguar scaled-title object source-buffer layout is still not independently reconstructed, so its geometry has NOT been changed.

### Explicitly requested cheats and configurable audio

- F12 > Cheats > Enemy Type: cycles Alien, Crawling Alien, Marine, Predator, Facehugger, Queen, and Generator, with a separately triggered **Kill Selected Type** command.
- F12 > Cheats > Kill All Enemies: triggers the same existing death state machine for all current-level active hostile classes; it deliberately excludes eggs that have not hatched, inactive corpses, scenery, pickups, and projectiles. It is not an automatic persistent kill-every-spawn toggle. Kill actions report a count in the host log.
- F12 > Cheats > Facehuggers Cannot Attach: Facehuggers retain movement/chase behavior but are prevented from entering/finishing their attach action. Already-started latches are interrupted before assigning `hugkill`. The option cannot retroactively remove a Facehugger that has already latched before being enabled.
- F12 > Cheats > Enemies Cannot Attack: prevents new ordinary enemy melee/ranged attacks, retains pursuit, stops damage in already-running melee/ranged attack frames, prevents new enemy projectile emission and enemy projectile direct-hit damage, suppresses Queen melee damage and generator shield melee, and protects against area damage from an in-flight NPC bolt explosion. Existing independent world hazards, environmental effects, and acid from alien corpses are not globally disabled. This is not the same as invincibility.
- F12 > Miscellaneous > Audio: Facehugged Pain Sounds and Audio: Facehug Shake Pain Sounds: two separate **persistent** booleans (`settings.cfg`), both default ON. The first mutes the player pain voice *while currently Facehugged*; it does not suppress damage, pain colors, or RNG. The second mutes only the player vocal strain on alternating-direction shake inputs; the Facehugger suction and struggle mechanics remain.

### Gameplay-preservation boundary

These are **opt-in PC features**. Unlike R184–R187, R188 necessarily edits three `src/game/` translation modules (`amp.c`, `player.c`, `mazescrn.c`) to add gated host checks to the original attack/voice sites, plus existing host F12 menu and its tests. **Do not claim all 33 original-derived source files are byte-identical to R187.** With every cheat off and both new pain options on, the original branches remain enabled and existing tests still pass. No creature replacement AI, object-resource substitutions, synthetic graphics, or changes to original ROM are introduced.

### Verification actually performed

- GCC strict Release executable: PASS; Clang strict Release executable: PASS (existing linker `.avp_game_state` section warning).
- Selected source regressions in both compilers: test_amp, test_enemy_marine, test_amp_projectile, test_amp_routine_closure, test_player_pain_option, test_pred_melee_hit, test_frontend_renderer, test_campaign_end, test_music, and test_pc_gameplay_host_order — PASS. Additional focused `test_pred_wristblade` shake-pain/escape test — PASS in both.
- Clang AddressSanitizer + UBSan `test_amp` — PASS. A separate attempt to link the isolated player test under AddressSanitizer with a different optimization setting was not successful due to missing unrelated host movement fixtures; do not claim it passed. Normal GCC and Clang player tests PASS.
- Source-generated settings files in both ROM-backed startup runs contain both new audio keys — VERIFIED.
- Real retail `AVP.jag` (4 MiB) SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b` — VERIFIED. GCC/Clang Xvfb startup reached the retail frontend, and both runs were deliberately stopped after 8 seconds; those are NOT actual interactive cheat/Facehugger gameplay tests.
- Full historical test suite, 3-campaign playthrough, user-device audio listening, and hardware-timed visual parity NOT RUN during R188.

### Still open

The original TOM scaled-logo image-buffer layout remains unresolved. Do not replace the current working title-object geometry using only compressed asset dimensions. Confirm live cheat menu behavior and interactions on Linux Mint; compare FILES 208 title RGB16 output with an original reference frame. Preserve accumulated source research, licensing and author attribution.


## R189 — Facehugger Egg enemy-type correction (23 October 2026)

The R188 selector had seven entries and incorrectly omitted `AC_EGG` (Facehugger Egg). R189 adds the eighth entry (`Facehugger Egg`) to the selectable Kill Selected Type menu. It uses the recovered original `make_dead_egg()` routine, transitioning killed eggs to dead template 56 while clearing their collision owner and disabling spawning, without cheat score. Kill All now covers eggs too. Five focused AMP-related regressions under each of GCC/Clang and Clang ASan/UBSan `test_amp` pass. Both Release builds compiled. Full interactive/menu and broad-suite tests were not performed. All unrelated behavior and credits remain preserved.


---

## R190 — PostFirst initial HUD / display-list handoff source fidelity

The retail-derived `src/game/maze.c::PostFirst()` runs `InitScrOverlays(); ScreenOff(); SetMazeList(); FadeUp(); savegame=0; end_count=0;`. `InitScrOverlays()` is defined in `src/game/mazescrn.c` and executes `init_screen_overlays` callback, `Init1stOvers()`, `StdHUD()` (the original `InitHUD()`), and `InitHUDPal()`, in that order.

R189's PC campaign route bypassed the composite with `Init1stOvers(); InitHUDPal();` and cleared `savegame`/`end_count` *before* `ScreenOff`, `SetMazeList`, `FadeUp`. This skipped the second HUD init and did not match the source sequence. R190 replaces the two separate calls with `InitScrOverlays()`, then orders the existing `ScreenOff()`, `SetMazeList()`, `FadeUp()`, `savegame=0`, and `end_count=0` as `PostFirst` does. `use_cocoon=0` is moved into the source-backed post-load / pre-`ResetMaze` phase. No new gameplay routine, color, camera animation, audio behavior, or arbitrary timing was added.

On campaign initialization the original HUD initializer clears stale message/tracker/palette bookkeeping, initial score-brush state, automap presentation flags, and cocoon-display entries. This is **new-campaign only**: existing ordinary level-to-level HUD/map state and active gameplay remain unchanged. Its interaction with original save-game state is dictated by the preserved `PostFirst` sequence, not newly invented save rules.


Full documentation: `R190_RELEASE_NOTES.md`, `R190_VERIFICATION.md`, `R190_ROM_TO_PC_FIDELITY_CROSSWALK.md`. R189 remains the last release without this correction; the proposed R190 Alien bite camera change was rejected and not shipped.


---

## R191 — Weapon HUD original-ROM audit (research only)

Original FILES 185–187 contain all weapon silhouettes; FILES 204 is the ammo brush. Original CPU `cur_weps`, `inwep_no/outwep_no`, and `inwep_bright/outwep_bright` expose owned/equipped state and six-step transitions, but PC software HUD drawing remains static. Exact retail Blitter pixel operations not recovered; no arbitrary highlight changes shipped. See R191 audit.

## R192 — SELECT briefing original-ROM correction (limited release)

Normal/details resource mapping confirmed directly from AVP.jag: Predator 206/215, Human 214/213, Alien 210/209. BigPEmu screenshot shows completed Marine corridor detail and green FILES235 text. `avp_gpu_frontend_select_briefing` reasserts detailed image role after SGCF/SGFI; SELECT text renderer uses original FILES235 glyphs in green. Regression passes both compilers, fails against R190; two strict Release executables and sanitizer check pass. Original game files and cheats unchanged. **Outstanding**: user-reported original selected portrait zoom mismatch, FM character selection instrument balance, and all three weapon owned/equipped/unavailable visuals. Do not claim these three fixed or original-perfect.


## R193 — paused F12 visibility and optional original JERRY waves

# Alien VS Predator (Atari Jaguar) — RE #19 R193: paused F12 and JERRY waveform crosswalk

Date: 2026-10-23. Baseline: R192 (no unapproved change to original game logic).

## Verified PC presentation bug and fix

R192's `avp_pc_video_present_pause` presented the paused framebuffer with host F12 menu composition disabled. R193 enables the existing menu compositor for pause presentation, **and** forces an immediate redraw on the F12 key event because the synchronous original pause input loop does not guarantee a regular host presentation callback. Navigation and submenu key presses also redraw while paused. No change to Jaguar pause gameplay, controls, or saved frame capture.

**Original-ROM integration:** Started the retail `AVP.jag` through the existing developer immediate-game launch mode under Xvfb. Captured live pause screen. Before the immediate refresh, F12 did not change the visible pixels. After the fix, the F12 menu appeared above PAUSED. Down/Enter entered the Cheats submenu, and the on-screen menu changed. This is live functional verification, NOT a comprehensive playthrough.

## Character-select music findings and bounded implementation

The cartridge contains the original FullSynth score and instrument-patch descriptors. The eight waveforms used by the original DSP are resident in **Jaguar JERRY hardware ROM**, not inside `AVP.jag`. The R192 PC synthesizer generated approximate replacement waves, which can change apparent instrument volume/timbre even if score events are correct.

R193 adds optional authentic wave-table loading from a **user-supplied** original 4,096-byte `jagwave.rom` with CRC32 **7A25EE5B** (reference: MAME JERRY ROM manifest). A valid dump replaces the existing host approximations with the actual 8 × 128 signed 16-bit table samples. Lookup order: `AVP_JERRY_WAVE_ROM` environment variable if explicitly set; otherwise beside the running executable; otherwise in the process's working directory. Invalid files do not replace the fallback waves. No proprietary hardware ROM or wave bytes are included with this release. The existing synthesized music still works without the additional hardware ROM.

**Limits:** Exact oscillator wave samples do not establish full DSP arithmetic, envelope, voice gain, stereo mix, instrument start timing, or sample-for-sample equivalence. R193 does not alter the master volume or claim 1:1 character-select music. Actual listening A/B and exact DSP trace remain open. Matching the **music volume** still requires authentic DSP mixer study.

## Outstanding user-requested issues (not fixed in R193)

- Selected-character GPU zoom: the current PC linear interpolation has not been proven against original Jaguar GPU code; no speculative new interpolation introduced.
- Weapon-HUD acquired/unowned/equipped highlights: source-level state and six-step brightness variables exist, but the exact Jaguar Blitter pixel operations have not yet been reconstructed. No arbitrary glow, shade, or opacity change was introduced.
- FullSynth voice-level/mixer fidelity remains unverified, even with a valid JERRY waveform ROM.

The R192 corrected post-Fire briefing image remains unchanged. Original `src/game` and Jaguar platform modules remain unchanged relative to R192.

## Verification executed

- GCC and Clang strict CMake Release builds: PASS after all code updates.
- GCC and Clang focused FullSynth, HUD, music, frontend, pause tests: PASS (run as separate executable tests prior to the last path-lookup-only update).
- R193 rejection test: truncated 4 KiB file or 4 KiB wrong-CRC file never activates exact waves: PASS.
- Running original cartridge under Xvfb, paused F12 visibility + navigation: PASS.
- Whole extremely expensive test suite and full interactive ending/campaign playthrough: NOT RUN. Hardware-exact selection music: NOT CERTIFIED.

## Copyright and preservation

Do not redistribute cartridge ROM, proprietary JERRY waveform ROM, extracted game assets, emulator ROM blobs, or older releases. Previous project credits and licenses are retained. Known working cheats, AI behavior, movement, weapon mechanics, and CPU view remain unchanged.



---

## R194 — RE #20 original-video-confirmed character selection enlargement

# Alien VS Predator (Atari Jaguar) — RE #20 / R194 original selection-zoom geometry

Date: 2026-10-23. Parent: R193. Scope: **SELECT chosen-portrait presentation only**; no 68000 gameplay, music, HUD, control, cheats, saves, pause/F12, or MJP script changes.

## Original retail and source evidence

- Canonical retail `AVP.jag` SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`; validated at 4,194,304 bytes. Original ROM data **not packaged**.
- Previously supplied BigPEmu retail recording `2026-10-21 15-37-18.mp4`, sampled at 60 Hz (original 1920×1080 capture of 320×240 Jaguar output, 3.75× source-picture scale). Private reference video **not packaged**.
- Original source-derived `src/game/mjp.c::Do_Selec` invokes SGCF, **50 VBL** pause, SGFI, **20 VBL** pause. Those instructions and host event cadence have NOT been changed.
- A completed original SOBJ/SCBITOBJ selected-card pose corresponds to x=60, y=18, scale 21/32. The original transition *holds*, then *contracts* to 18/32, and advances one original scale level every ~3 VBLs to 32/32. The R193 host used an invented continuous linear rectangle interpolation for all 50 VBLs and did not reproduce that contraction or integer stepping.

### Measured original rectangle geometry

The video display area begins at (x=382,y=90) physical capture pixels, with each nominal source pixel 3.75 physical pixels. Bounding boxes reflect the displayed card border and are affected by scaling/rounding/clipping of edge pixels. Representative original frames:

| Capture position (s) | Measured screen rectangle (physical pixels) | Scale | Derived native rectangle (pixels) |
|---:|---|---:|---|
| 27.067–27.100 | x603, y157, 789×593 | 21/32 (hold) | x60, y18, ~210×158 |
| 27.133 | x644, y195, 676×507 | 18/32 | x70, y28, ~180×135 |
| 27.167 | x626, y187, 713×537 | 19/32 | x65, y26, ~190×143 |
| 27.267 | x588, y168, 789×594 | 21/32 | x55, y21, ~210×158 |
| 27.467 | x513, y131, 939×702 | 25/32 | x35, y11, ~250×188 |
| 27.667 | x438, y93, 1089×815 | 29/32 | x15, y1, ~290×218 |
| 27.833 | x382, y90, 1178×900 | 32/32 | x0, y0, 320×240 (right clipped in capture) |

## Implemented in R194

`src/jaguar/avp_gpu/frontend_renderer.c::frontend_blit_select_zoom_cross` now keys the authored-pose path to the existing original SOBJ pose state. Holds the initial card through tick 3; from tick 4 uses scale `min(32,18+(tick-4)/3)`; the resulting source-plane sampling and native-pixel rectangle positions use integer stepping instead of R193's continuous interpolation. The 50-tick source-owned CPU handoff and its 16-phase RGB16 cross remain intact. A programmatic/manual direct-selection path lacking a fully authored SOBJ retains the R193 fallback, to avoid changing unsupported paths.

`tests/test_frontend_renderer.c` adds a stateful SGCF + TICK regression that checks actual 18/32, 19/32 and full-screen card boundaries, verifies the first pose, and confirms presentation itself does not advance simulation. The framebuffer test fixture is explicitly initialized before allocation. No production diagnostics or temporary instrumentation are included.

## Verified

- GCC strict CMake Release `avp_pc`: **PASS**.
- Clang strict CMake Release `avp_pc`: **PASS**.
- GCC and Clang optimized standalone `test_frontend_renderer`: **PASS**, including all prior renderer assertions and new step-boundary tests.
- GCC and Clang focused original-MJP, frontend fade, HUD fade, PC fade clock, and music regression executables: **PASS**.
- Both native executables boot the verified real retail ROM through Xvfb, discover the original 240 FILES records and 60 AMP placement lists, enter title/frontend and run until intentionally stopped after eight seconds. This **does not** establish an interactive A/B zoom match.
- Existing full regression script on GCC hits a **pre-existing missing test-only link dependency** in `test_alien_real_hits`: `AreaAmpDamage`. That test's link command omits its local stub. A local-only runner skipping that test continued past numerous existing regressions but exceeded the execution window at the extremely expensive `test_sprite_column_cache`; the entire suite has **NOT PASSED**. No permanent changes to the test runner or Alien game logic were made.

## Remaining gaps — not fixed

1. Original **weapon HUD unavailable / owned / equipped highlighting**: exact Jaguar MAZESCRN Blitter operation against the source `hud_pic` still unrecovered. Existing `cur_weps`, `inwep_no`, `outwep_no` and original six-update fade counters are known but the host currently paints static FILES 185–187 weapon silhouettes. Do not substitute guessed glows/masks; recover original pixel algorithm.
2. Original **character-selection music instrument volume balance**: optional 4-KiB exact JERRY waveform ROM support from R193 persists, but DSP envelope, mixer, voice gain, stereo, sample timing and FullSynth output still lack parity proof.
3. Selected portrait **GPU texture/blend and per-pixel scaling**: the external recording proves *geometry and stepping*, not the exact TOM GPU/OP source-plane, blend arithmetic, border pixels or subpixel rounding. Further original vs PC interactive/pixel comparison remains necessary; do not represent geometry parity as a complete 1:1 character-select certification.
4. Original SELECT briefing after Fire: preserve R192 detailed artwork and green text correction; no change in R194.
5. Paused F12 overlay: preserve R193 redraw fix; no change in R194.

## Distribution, provenance and preservation

No commercial `AVP.jag`, ROM content, private gameplay video, proprietary JERRY wave ROM, extracted graphics/sounds, save files, cache or prior release binaries are bundled. Source's prior `LICENSE.md`, `CREDITS.md`, `PROVENANCE.md`, and `THIRD_PARTY_NOTICES.md` retained. This is a narrow video-evidenced presentation correction only; previously rejected Alien bite world-camera motion remains absent.


## R195 — character-selection portrait source-space parity repair (2026-10-23)

# Alien VS Predator (Atari Jaguar) — RE #20 / R195
## Original character-select portrait repair (2026-10-23)

**Parent:** R194. **Scope:** original Jaguar character-selection portrait presentation, not music/HUD/gameplay.

### Proven R194 faults addressed

1. **Mismatched picture coordinates:** In `frontend_blit_select_zoom_cross`, the old portrait's source texel was addressed using the moving card's `SCBITOBJ` source coordinate (`ix * 32 / scale`, `iy * 32 / scale`), whereas the incoming detailed portrait was indexed using **the absolute output framebuffer x/y**. This displays two different parts of the character at the same rendered pixel while their assets cross, causing visible doubled characters, typography, borders and false fade artifacts. R195 uses **the exact same scaled object-source coordinate for both image planes**. Source-space correctness is directly checked by a new regression with a distinguishable single texel at `source(0,0)` and moving output `screen(60,23)`.
2. **Leftover invented crossfade duration:** R194 changed the scale geometry but retained an invented linear color blend over all **50** selection pause VBlanks, independent of the observed portrait cross. The user's BigPEmu recording at 27.13..27.33 seconds shows the image content settling near the start of the 50-VBL enlargement, not ghosting for almost a second. R195 finishes the existing original `RGB16` cross arithmetic within eight graphics updates after the three-frame hold while the card continues to scale for the CPU-owned 50 updates. The CPU timing is unchanged; the total drawing interval and the subsequent SGFI/20-VBL interval stay unchanged.
3. **Leftover fallback geometry:** For an alternate selection path without a valid original SOBJ pose, R193/R194 drew a host-authored, continuously interpolated screen rectangle. This path now has **no simulated scale motion**: it cross-renders at native screen size until the actual CPU handoff. Authored SOBJ-backed selection still uses the exact discrete R194-observed 18..32/32 OP geometry. This fallback is not a substitute for the original SOBJ path.

### Original effects deliberately *not* removed

The original BigPEmu video visibly dims the **completed detailed portrait** around 29.1..29.4 seconds before text appears. `SGFI` is a distinct later effect that follows `SGCF` in original `Do_Selec`, and is kept intact. Removing **all** fades would itself break retail fidelity. The JagPEG portrait artwork, original OP integer scale, retail `SGCF`/`SGFI` CPU event ordering, 50/20 VBlank waits, briefing art/text, original game code, music, F12, cheats, controls, saves and HUD are unchanged.

### Tests / evidence / limits

- Original user-supplied retail capture: `2026-10-21 15-37-18.mp4`, most useful confirmation frames approx 27.1–27.9 s; briefing darkening approx 29.1–29.4 s. Private footage is **not** packaged.
- R194-to-R195 source difference: ONLY `src/jaguar/avp_gpu/frontend_renderer.c` and `tests/test_frontend_renderer.c`, plus new R195 documentation/addendum.
- GCC `-Wall -Wextra -Werror` optimized frontend regression: PASS.
- Clang `-Wall -Wextra -Werror` optimized frontend regression: PASS.
- GCC strict CMake Release executable: PASS.
- Clang strict CMake Release executable: PASS.
- Verified user's 4-MiB retail `AVP.jag` booted in the new GCC build under Xvfb and decoded the original FILES resources: PASS. The input-injected live recording did not successfully trigger selection, therefore **a complete live before/after interaction and pixel-perfect parity are NOT claimed**.
- The broader pre-existing suite's missing `AreaAmpDamage` link dependency is outside this fix and is not silently presented as passed. Neither full campaign nor hardware-exact Jaguar GPU rendering has been certified.

### Next parity boundary

Image source alignment and source-scanline geometry are corrected, but exact retail GPU color blend dispatch, border texels and selected-art cross timing are not proven instruction-for-instruction. Use original retail GPU opcode/register evidence and original gameplay video to tighten those only; do not return to fake 50-tick fades or host-generated image deformation.

No commercial ROM, original gameplay recording, extracted proprietary media, debugger artifacts, or `jagwave.rom` is redistributed. Preserve original attributions and licenses.



---

# R196/R197 RECOVERY from the surviving R195 full release

**This is NOT an original byte-for-byte copy of the deleted R196 or R197 releases.**
The user lost the original R197 source, binaries, and extracted worktree after deleting files to reclaim storage. Reconstructed here from the untouched R195 GCC/Clang full-release archive (SHA256: c9b498213255659ca940e3e0217a9299e3564782874702635d5c5237b1ff6075), the surviving original R196 and R197 research reports, and primary retail-ROM inputs for smoke testing. The original R195 archive is not bundled.

## Recovered R196 presentation correction

R195's SELECT SOBJ OP YPOS was treated as display-relative. Original SetScreen(320,240) NTSC VDB is $001C VC half-lines, therefore presentation Y screen = OP Y minus 14. The change is restricted to SCBITOBJ carousel objects and the first three SGCF hold ticks; original game `mjp.c` state and subsequent non-OP host zoom math are not touched. Tests were updated to assert the corresponding active-screen pixels, without drawing new effects. Full original GPU zoom and artwork cross fidelity remain unverified. Reference: `R196_TOM_OBJECT_PROCESSOR_VERTICAL_ORIGIN_AUDIT.md`.

## Recovered R197 optional PC Smooth Presentation correction

`avp_gpu_snapshot_sim()` now records previous overlay visibility, player species and current weapon slot, alongside the existing sprite ID and authored positions. During a continuously visible Alien weapon (slot 1 claw/tail/bite source data; actual slots defined in the source command table), positional interpolation may continue when the *original ROM overlay frame ID* changes. No sprite/image interpolation is synthesized; original 10 Hz command frames and combat logic are unchanged. The 32-pixel host-only motion cutoff is disabled **only** across a continuous selected Alien weapon; other original discontinuity behavior remains.

Host rendering now advances a late `next_render` to the next slot on the original 60-Hz presentation grid, not `now + frame_period`. `next_sim`, MovePlayer and original Jaguar update timing do not change. Reference: `R197_ALIEN_ATTACK_SMOOTH_PRESENTATION_AUDIT.md`.

## Recovered build and verification (this reconstruction)

- GCC and Clang strict Release builds: PASS, performed on this recovered tree, not inherited from previous reports.
- GCC and Clang focused frontend, interpolation, species-weapon-cycle, first-person ROM descriptor and high-resolution overlay composition tests: PASS.
- Verified user retail `AVP.jag` SHA256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b` (private, excluded). Both executables reached the retail frontend under Xvfb. Process was stopped after a bounded smoke-test window. **No interactive Alien game-loop test in this recovery**.
- Full regression suite, hardware motion/video A/B and full campaign runs: NOT RUN / NOT CERTIFIED. Earlier reported test runner linker issues remain unresolved.
- Only the eight documented source and test files differ from the supplied R195 ZIP before the report/addendum recovery files were added; no original 33-file game logic, cheats, audio source, saves or control source was changed.
- Recovered release is named `R197_RECOVERED` and must never be represented as hash-identical to lost R197. Reconstructed code itself is independently reviewable; exact equivalence to lost R196/R197 sources is **not proved**.



---

# R198 — deadline-aware host display pacing (RE #20)

**Starting point:** recovered R197 source reconstructed from the surviving genuine R195 archive and the R196/R197 reports. Its missing original binary/source hash equivalence is **not** claimed or reinstated by this revision.

The host's R197 loop used a pre-input/pre-simulation monotonic time to decide whether a 60 Hz render was due, and slept a fixed 2 ms after every loop even when the next display, VBlank, or 10 Hz gameplay event was imminent. This could skip a presentation deadline before the next loop. R198 refreshes `now` at the presentation decision and bounds the sleep by the earliest pending event (max 2 ms to retain the existing input service frequency). The phase-anchored R197 `next_render` behavior and authoritative Jaguar `next_sim` gameplay timing remain unchanged.

**Source files modified:** `src/platform/pc/pc_main.c`, `include/jaguar/avp_gpu/presentation_interp.h`, `src/jaguar/avp_gpu/presentation_interp.c`, `tests/test_presentation_interp.c`. All original game translation `src/game/*.c` and original assets unchanged. No production instrumentation, new effects, interpolated ROM art, or physics modifications.

**Verification:** GCC and Clang strict Release builds passed. Focused GCC and Clang host interpolation/deadline regression passed. Both binaries loaded verified original retail AVP.jag and reached title frontend under Xvfb. Full in-game diagonal movement comparison, frame-time performance confirmation, JERRY sample-exact audio, original GPU portrait, and weapon-HUD indexed Blitter parity remain **unverified**. A bounded startup check is not a three-species gameplay certification; old full-regression test-harness issue remains.

See `R198_HOST_FRAME_DEADLINE_AUDIT.md` for evidence and explicit verification boundaries. Carry these known limitations forward; do not reintroduce fixed 2 ms oversleep or claim the symptom eliminated without actual gameplay measurement.

---

# R199 — Alien/Marine weapon introduction original command-state presentation

R198 carried an R97 host-only `intro_preview` code path that computed a future `move_in` position before the actual 10-Hz weapon command frame had executed. It affected rendering even with Smooth Presentation off. The preserved original Jaguar C reconstruction (`MAZESCRN.S` translated) includes `frame0` and an original command interpreter that later consumes `move_in`, but has no prospective pose preview. R199 removes the speculative extra renderer path and related struct fields so first-person overlays always receive game-owned positions.

GCC/Clang strict Release and focused original script/first-person descriptor/intro positioning/presentation tests passed. Both binaries booted the verified original cartridge into the title frontend. No sound asset, SFX dispatcher or attack script was modified. Interactive frame-by-frame comparison against original Jaguar for every Alien introduction remains outstanding. See `R199_WEAPON_INTRODUCTION_SOURCE_PARITY_AUDIT.md` for precise states and verification limits. Preserve the recovered R197 provenance note; neither byte-level parity with the deleted R197 nor whole-game 1:1 fidelity is certified.


---

# R200 — ROM/source weapon-transition research and mandatory executable packaging

**Base:** R199 original production source is unchanged. R200 adds a source-backed research report only; no claim that the rapid Alien weapon lowering/raising is corrected. The reported source-command handoff remains unresolved pending retail ROM Object Processor display-list timing evidence. Attack sounds remain untouched. See `R200_ALIEN_WEAPON_TRANSITION_ROM_SOURCE_CHECKPOINT.md` for input order, original-script crosswalk, logical coordinates, verification limitations, and the further hardware proof needed.

**Permanent distribution rule confirmed by user:** Every revision or research checkpoint sent as a release MUST include freshly compiled GCC and Clang Linux executables with executable permissions and full current source and cumulative addendum. Never issue a release document as the only deliverable. No production diagnostics, approximation patches, or unrelated changes. Do not imply a bug is fixed simply because a binary was built.

**Preservation:** Underlying R199 production source unchanged. Recovered R197 limitations and all past licensing/credit notes preserved. Original ROM, user videos, hardware ROM, and saves omitted from distribution.


### Fresh R200 checkpoint build verification — 2026-10-24

- Production C/C++ sources: byte-identical to R199 in the recovered working source tree; no new gameplay/graphics/sound implementation was attempted.
- GCC 14.2.0, strict `-Wall -Wextra -Werror` Release CMake/Ninja executable build: **PASS**.
- Clang 17.0.0, strict `-Wall -Wextra -Werror` Release CMake/Ninja executable build: **PASS**.
- Both are native ELF Linux x86-64 executables and packaged mode `0755`.
- Both startup smoke runs with the user's verified original 4-MiB `AVP.jag` under Xvfb recovered 240 FILES records, 60 retail AMP lists, original textures, and reached the retail frontend: **PASS**. Processes were deliberately stopped after eight seconds, not claimed as clean game exit or playthrough. ALSA attempted local audio init with no hardware and logged errors in this environment; sound engine behavior and source are unchanged.
- Full automated regression suite, interactive weapon-dip replay, and hardware 1:1 visibility timing: **NOT RUN / NOT CERTIFIED**. No claim of an Alien dip fix.
- Contents: source, README, cumulative addendum, research checkpoint, fresh GCC executable, fresh Clang executable. No commercial ROM, reference video, user save, proprietary hardware wave ROM, nested historical releases, or diagnostic builds.


---

# Alien vs Predator (Atari Jaguar) — RE #20 / R201

## Scope, original authority and status

**Retail cartridge:** `AVP.jag`, 4,194,304 bytes, SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`.
**Baseline:** R200 (R199 gameplay with an R200 research report). **R201 is a narrow defined-arithmetic correctness fix, not a certified resolution of the recurring Alien weapon lowering/raising.**

The preserved original Jaguar-derived command definitions have the Alien tail, claw and bite `frame0`, `move_in`, `move_out`, and attack streams. The host `src/game/mazescrn.c::execute_cmd()` handled four 16.16 conversions by left-shifting **signed negative** 16-bit values. Under ISO C, signed left shift of negative values is undefined. This affects source commands such as tail `OFFSET_POS(60,-60)`, tail `SET_VEL(-30,30)`, and claw attack `OFFSET_POS(-24,-72)`. The original 68000 instruction math has defined two's-complement 32-bit results.

## Change

Replace those four signed shifts in `AVP_WC_SET_POS`, `AVP_WC_OFFSET_POS`, and `AVP_WC_SET_VEL` with multiplication by 65536. For every signed 16-bit command value from -32768 through 32767, the result fits exactly in signed 32-bit and produces the same 16.16 bits as the Jaguar's signed displacement. No changes to command arrays, stage timing, weapon switching, move-out/move-in sequences, audio, input, damage, species rules, or renderer. This is **not** a new animation, predicted pose, or smoothing fallback.

## New source-command regression

`tests/test_species_weapon_cycles.c` now asserts actual interpreter positions after frame0 and two move-in ticks for each Alien weapon:

| Weapon | frame0 (x,y) | first update | second update |
|---|---|---|---|
| Tail | (20,-30) | (50,-60) | (20,-30) |
| Claw | (24,72) | (24,132) | (24,102) |
| Bite | (0,0) | (0,60) | (0,30) |

Coordinates above are signed 16.16 integer parts in **CPU weapon state**, not verified on-screen pixels. Additional existing tests preserve weapon script behavior and SFX identities without changing sounds.

## Remaining uncertainty (do not misrepresent)

The user's rapid dip complaint remains unresolved. The original Jaguar main loop calls `PreFrame` and `SwapScreens` after `UpdatePlayer`, whereas the PC overlay renderer reads the live weapon state at display time. A different object-list publication boundary might explain a pose discrepancy, but source order alone does not establish which object phrases were visible on a given VBlank. **No guessed one-frame delay, position clamp, artificial transition, or weapon-state rewrite was introduced.** A display-list/ROM-trace and original-game matching-input A/B comparison are required to justify a presentation change.

## Verification (2026-10-24)

- `gcc` and `clang` strict CMake Release builds: PASS.
- Both compilers' real Alien and Predator weapon-script tests with new position assertions: PASS.
- Both compilers' first-person overlay descriptors: PASS.
- Original host simulation update-order regression: PASS.
- Verified retail ROM was run for nine seconds under Xvfb with both binaries. Logs reached `Retail frontend: translated NewTitle/MJP campaign selection.` Exit code 124 was expected from the timed smoke run; SIGTERM during timeout does **not** indicate a spontaneous gameplay crash.
- Full interactive side-by-side Alien switch visual equivalence: NOT VERIFIED. Full regression suite: NOT RUN.

## Distribution rules

Issue both GCC and Clang Linux x86-64 executables with complete current source and cumulative addendum. Preserve executable bits, original credits and licenses; do not distribute any commercial ROM, proprietary Jaguar hardware ROM, extracted asset or older archive. No diagnostic instrumentation was added.


---

# R202 — Marine weapon equip display regression restoration (2026-10-24)

**Parent:** R201. **Scope:** Undo the R199 regression in Marine first-frame weapon presentation only. This does not claim to fix Alien rapid-tapping/equip transitions.

## Proven regression

The R98 release notes document a first-frame fully-equipped weapon glitch in Marine slots 1–4. R98 had corrected it by presenting the first original `std_in` move frame when the weapon was installed but `update_wep()` had not executed its first command. In R199, the `intro_preview` state in `avp_mazescrn_get_overlay_state` and its use in `software_renderer.c::overlay_first_person` were removed for every species. This inadvertently removed the previously established Marine correction and reintroduced the user's observed glitch. R200 and R201 inherited it. The R198 archived implementation, R199 source diff, and R98 release notes corroborate that history.

The original Marine `std_in` commands are `OFFSET_POS(0,100)`, `SET_VEL(0,-10)`, `SET_TIME(9)`, `END_FRAME`, producing first movement position `(0,+90)` in the game's 16.16 coordinates. This is taken from original reconstructed MAZESCRN gameplay commands, **not** from a newly designed easing curve. R202 restores the existing R98 **presentation-only** read-ahead strictly for `player_type==PT_HUMAN`. It does not execute commands, advance animation pointers, change timers, or mutate `wep_x`, `wep_y`, or velocities. The renderer applies it only on the first pending `move_in` frame; otherwise the existing rendering path is unmodified. This handling functions with Smooth Presentation enabled or disabled.

## Code changes, limited to four files

- `include/mazescrn.h`: restores `intro_preview`, `intro_x`, `intro_y` as output-only presentation fields.
- `src/game/mazescrn.c`: restores R98's bounded read-only command interpretation for **Marines only**. Alien and Predator overlay accessors return `intro_preview=0`.
- `src/jaguar/avp_gpu/software_renderer.c`: restores the preview consumption and the interpolation exclusion during the Marine introduction frame.
- `tests/test_pred_wristblade.c`: verifies the first frame for all four Marine weapons; subsequent frame after actual command execution; a real Marine slot-1 to slot-2 change; unchanged Alien tail/claw/bite first poses, subsequent step, and no preview for Predator wrist blades. Getter calls cannot advance original weapon state.

No production sound system, SFX identity, Alien or Marine combat commands, weapon definitions, movement, ROM assets, controls, save/EEPROM logic, or game loop timing changed. This is an explicit regression repair, not a new author-designed animation.

## Verification completed

- Strict GCC Release compiled: PASS.
- Strict Clang Release compiled: PASS.
- GCC + Clang real Marine switch / first-pose / Alien first-pose / Predator wrist / preserved SFX test: PASS.
- GCC + Clang Alien/Predator original weapon-script cycles: PASS.
- GCC + Clang original first-person overlay descriptors, native scaling compositor, presentation-interpolation tests: PASS.
- Both executables ran with verified 4 MiB retail `AVP.jag` SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`, decoded 74 original textures, and reached title frontend under Xvfb: PASS. The timed smoke tests exited by external timeout, not gameplay completion.
- Interactive Marine weapon-switch visual match against original Jaguar hardware: NOT completed.
- Full C/C++ regression suite and complete campaigns: NOT run for R202.

## Historical fidelity boundary

The restored R98 correction previously solved the PC Marine first-frame regression and retains the underlying Jaguar-authored `std_in` values. It is nonetheless a PC presentation reconstruction: the exact 68000-to-Object-Processor display-list publication timing has not been instruction-by-instruction verified. Do **not** present R202 as definitive hardware-exact OP timing. That pending audit is separate from this necessary restoration of working Marine behavior.

## Other open issues

- Alien rapid bite/tail tap transitions still show unexpected lowering/raising. R202 intentionally does NOT apply the Marine preview to Aliens; recover Jaguar-visible display-list timing and compare original live footage before changing Alien switch behavior.
- Earlier portrait scaling/fade, HUD ownership highlights, and FullSynth parity limitations remain unresolved as recorded in prior addenda.

## Distribution

Always ship both executable Linux builds, entire current source, and cumulative addendum. No copyrighted Jaguar ROM, original video, JERRY ROM, user saves, or debug instrumentation. Preserve original credits and license notes.

---

# R203 — Alien first-visible weapon equip pose and interpolation handoff (2026-10-24)

Parent R202 (Marine weapon switching confirmed restored by user). Target: the Alien claw/bite/tail equipping/dequipping visual lurch under rapid bite/tail button presses, even with Smooth Presentation off.

**Root-cause candidate at source level:** `new_weapon()` executes the original `frame0` commands and installs `move_in`, but the first authored move-in command is not consumed until the following gameplay update. R202 displays `frame0` as the new Alien sprite's first pose, then moves it down abruptly one 10 Hz tick later. R98 solved the analogous Marine visible-pose discontinuity; R203 extends the exact same read-only presentation strategy to Alien **using each weapon's actual `frame0` offset**, not the Marine screen origin.

Source `frame0` -> source first `move_in` pose in whole pixels: tail `(20,-30)` -> `(50,-60)`; claw `(24,72)` -> `(24,132)`; bite `(0,0)` -> `(0,60)`. The simulation still runs all source commands at the original timings, with no special handling of weapon requests or actions. The host GPU presentation snapshot also captures the corrected first *visible* Alien position, preventing the Smooth Presentation interpolator from redisplaying the unshown initial `frame0` pose after the first move-in tick. This snapshot substitution is Alien-only; Marine/Predator logic remains as in R202.

**Files changed:** `src/game/mazescrn.c`, `src/jaguar/avp_gpu/software_renderer.c`, a comment in `include/mazescrn.h`, strengthened `tests/test_pred_wristblade.c`, added `tests/test_alien_intro_snapshot.c`, and registered it in `tests/run_tests.sh`. No sounds or original weapon script arrays, input selection, damage, gameplay rates, world renderer, EEPROM, AI, HUD, or terminal code changed.

**Verification:** strict native GCC Release PASS; strict native Clang Release PASS; both compilers' Marine/Alien/Predator weapon tests, authentic alien action cycles, first-person overlay tests, GPU snapshot test, presentation-interpolation and native composition tests PASS. Original player-host gameplay and PostFirst ordering static tests PASS. Both executables started under Xvfb with the SHA-256-verified retail 4 MiB `AVP.jag`, found 240 FILES records, decoded 74 JagPEG textures and reached the retail frontend. Timed termination is not a gameplay crash or full campaign test.

**Limit:** The user must still validate actual fast Alien taps in running gameplay (Smooth Presentation off AND on). Jaguar OP visible-frame instruction-level trace and matching reference gameplay capture are pending, so no 1:1 hardware frame-parity or complete bug resolution claim is made. Previous unresolved tasks remain open. Each release, including this one, ships GCC and Clang Linux executables, complete source, cumulative addendum and license credits. ROM, extracted copyrighted media and proprietary hardware ROM are NOT bundled. Full end-to-end game-playthrough is not claimed.

For the detailed source command and regression audit see `R203_ALIEN_WEAPON_EQUIP_FIRST_VISIBLE_POSE_AUDIT.md`.

---

# R204 — Title logo original half-line geometry checkpoint (2026-10-24)

# R204 — Retail title-logo Object Processor half-line positioning audit

Date: 2026-10-24. Baseline: R203, which user confirms improves Alien rapid-tap weapon switching and restores Marine switching.

## Original evidence and fixed error

Source: original user-owned 4,194,304-byte AVP.jag (SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`), preserved matching retail `src/game/mjp.c` reconstruction (`Make_TLi`, `Make_New`, `Update`, `Update2`), original Jaguar `InitVideo`/`InitMJP`/`SetScreen`, and Atari Jaguar TOM Object Processor technical reference (Object Processor BITOBJ/SCBITOBJ YPOS in half-lines, first phrase bits 3..13). Reference: https://asterick.github.io/jag-docs/tom/object-processor.html . The original opcodes and decoded bitmap assets are untouched.

For NTSC, `InitVideo` sets `video_vcenter=$10C` and `InitMJP` calls `SetScreen(320,240)`, yielding `VDB=$10C-$F0=$1C=28` **half-lines**, so first displayed object-row native Y = `(YPOS - 28)/2`.

Alien title slot 2: `Make_TLi` selects `Ob_Pos_Y=Zero_Line+$20`, `Make_New` encodes it with `Ob_Pos_Y<<4`, giving `YPOS=2*(28+32)=120`. Thus visible native Y `(120-28)/2=46`. R203 incorrectly used 32. X and width follow the preexisting, original `Update` words without adjustment.

Predator title slot 4: `Update2` explicitly writes `YPOS=(High_Line<<1)+$D8-(p*4+(p>>1))`, where `High_Line=Zero_Line=VDB=28` on NTSC. At `p=1`, YPOS=268 and displayed Y=(268-28)/2=120. At `p=33`, YPOS=124 and displayed Y=(124-28)/2=48. R203 incorrectly used the raw expression `$D8-(p*4+(p>>1))`, drawing Predator from 212 down to 68 rather than from 120 up to 48. This is the principal source-backed title logo misalignment. Both sprite assets, phase/X trajectories, scaled sizes, blend/transparency, legal text and menu behavior stay as in R203.

This correction changes only the host frontend rendering function and its existing regression test; no source `src/game/` or audio code is changed. Both settled Alien and Predator logos now align vertically (Y 46 vs 48), consistent with the Jaguar title layout.

## Limits / unresolved title and text presentation

**Not certified 1:1 to a Jaguar framebuffer.** The current title background placement, 320x228 host aperture versus 320x240 MJP, title background/credits position, CPU/OP list handoff and original reveal/fade timings still require hardware or user-supplied reference video frame-by-frame comparisons. The original R147 scrolling Credits and title fade/legal text remain video-referenced reconstructions, not fully decoded OP routines. Do not claim the entire title is finished.

**Text-color corruptions not yet fixed in R204.** The title selector currently forces neutral grayscale from a source CRY glyph intensity; the computer terminal uses FILES 102 entries 252..255 as a CTEXT 2bpp palette, but R101 explicitly left its original OP INDEX unverified. The source and hardware evidence here does not establish which reported corrupted colors are incorrect or what they must be replaced with. Accordingly R204 retains the existing colors rather than guessing. Needs original screenshot(s) distinguishing title/menu text vs ACCESS DENIED vs SELF DESTRUCT and the relevant OP object bank selection and original source color values. Do not change the working Marine, Alien or Predator attacks or any sounds.

## Verification

- GCC and Clang Release, strict: PASS.
- GCC and Clang frontend raster regressions including new original YPOS math: PASS.
- GCC and Clang MJP control-script, terminal color and existing Alien first-pose regression tests: PASS.
- Retail-ROM Xvfb boot to frontend under GCC and Clang: PASS. Processes stopped by intentional 6-second timeout, not crashes.
- No interactive original Jaguar A/B comparison, complete suite or campaign runs; no pixel-parity claim.
- Both compiled Linux executables, complete current source and cumulative addendum included. ROM and extracted copyrighted assets are excluded.


---

# Alien vs Predator (Atari Jaguar) PC port — RE #20 / R205
## Retail ROM title Object Processor and font-cell correction

**Date:** 2026-10-24. **Baseline:** user-confirmed R204 (Marine weapon equip restored in R202; Alien switch presentation improved in R203). **Scope:** PC-native MJP frontend raster and its test only; absolutely no weapon, player, sound, music, Jaguar gameplay, or save code changes.

## Primary original-cartridge evidence

* Retail `AVP.jag`: **4,194,304 bytes**, SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`. This user-owned ROM is **not included** in the release.
* Original ROM stream beginning at cartridge file offset `$3804` inflates as gzip to the retail 68000 program, **99,072 bytes**, SHA-256 `c8c8de5b3723c56070ec9b6195e8d191101071c3d9e2b9de90b9bd400cdf4b53`. Discrete code bytes independently inspected at original CPU addresses `$01E240` (Make_New), `$01E530` (Make_TLi), `$01E706` (Update2), `$01E7B4` (Update).
* `Make_TLi` (`$01E530`) constructs **object slot 0** as the **unscaled 320x280 title bitmap** with `Ob_Pos_Y=Zero_Line`. `Make_New` (`$01E240`) encodes that original position into Object Processor phrase 1 by `Ob_Pos_Y << 4`, meaning the TOM YPOS field (phrase bits 3..13) equals **2×Ob_Pos_Y**. Original NTSC `InitVideo` + `SetScreen(320,240)` yields `VDB=$001c` = 28 half-lines, while `Zero_Line=28` remains set by `InitMJP`. Consequently the background object starts at `YPOS=56` and appears at hosted *active* framebuffer row **(56-28)/2=14**. The independent logo objects already use this same OP coordinate mapping in R204. Other video modes/720p presentation still require their own verification.
* The retail FILES.DAT archive was recovered at file offset `$2f8178`, containing 240 records. **Record 208** is the source 320x280 JagPEG title bitmap. R204 placed its first source row at screen Y=0 and squeezed 240 source scanlines into the 228-row hosted gameplay buffer. This contradicted the BITOBJ position and the fact that the original OP draws **unscaled 1:1 source scanlines**.
* **Record 234**, an original gzip-compressed CRY16 font sheet, inflates to **61,440 bytes = 320×96×2**; decoded SHA-256 `5b1b85764c9765070724d83762b0a37a2501235c82ae6573514aef8f3d391764`. Source row is **32 glyphs each 10 pixels wide**. The original `Fame_Tex` increments the *screen destination* by **11 pixels** to leave one pixel of spacing. R204 incorrectly used **11 for the source-cell stride**, so glyphs read neighboring letters' CRY color/chroma and the rightmost three of each 32-glyph source row were dropped (`gx+10>320`).

## Narrow production changes

1. The title bitmap's **only** unscaled 320×280 source now starts at active screen Y=14 and samples image row `y-14`, with no vertical resampling. The rest of the original 320x228 host framebuffer is merely a clip aperture. This applies to the shared TITLE/CREDITS base bitmap; other frontend pictures use their existing render paths. Independent Alien/Predator sprite phase/X/Y/scale formulas **remain unchanged**. Their Jaguar GPU allocation/source-buffer geometry remains unverified, so no substitute offsets or rescaling were invented.
2. Both `title_menu_glyph` and `fame_font_glyph` now read glyph pixels at `gx=(index&31)*10` from the **ROM's** 320-pixel font row. Fame/menu output still advances 11 pixels per character. The original CRY colors for Fame glyphs are untouched. The host-authored neutral-ink title selector remains unchanged: original OP ink/color source for that separate overlay has not been verified.
3. `test_frontend_renderer` now checks top blank 14 lines, exact source row 0 at screen row 14, row 100 at 114, row 213 at 227, equivalent CREDITS alignment, and ability to draw glyph 31 (`@`) at original source x310. Prior tests were accidentally hardcoded to the incorrect 11-pixel **source** stride and background y=0; those assertions are replaced with the ROM-backed geometry.

## Verification performed

| Check | Result |
| --- | --- |
| Exact user retail ROM SHA-256 | MATCH |
| Direct retail program and FILES 234 GZIP decompression/hashes | MATCH |
| Original 68000 CPU instruction-range bytes `$1E240/$1E530/$1E706/$1E7B4` | INSPECTED |
| GCC and Clang strict CMake Release build | PASS |
| GCC and Clang MJP and automatic-title-menu regressions | PASS |
| GCC and Clang title/font frontend raster regression | PASS |
| GCC and Clang Alien introduction, species-weapon and presentation snapshot regressions | PASS |
| GCC and Clang ROM boot under Xvfb | PASS to retail frontend; externally stopped after intentional seven-second timed run |
| Live original-hardware/logo pixel A/B | **NOT PERFORMED** |
| All computer/terminal/self-destruct text-color palettes | **NOT YET VERIFIED/CORRECTED** |

### Remaining work and limitations

* This is source-backed title **coordinate-space and glyph-source sampling** parity, not a claim that the complete fade, title animation, lettering ink, logos' decoded JagPEG destination buffers, legal notice, or OP list commit behavior is 1:1. Those parts still use earlier partly host-authored presentation and require direct ROM GPU/OP reconstruction and hardware capture comparison.
* The user's **reported text-color corruptions** may involve more than the glyph-cell contamination fixed here (e.g. terminal ACCESS DENIED, self-destruct, and title menu grayscale). **Do not assign guessed palette values**; recover the specific original OP CLUT/index/brush mapping and verify visually.
* Original MJP CPU and gameplay C sources, sound/music descriptors, animations, savedata, F12 features, Marine R202 and Alien R203 equip improvements are unchanged. No diagnostics or instrumentation code is added to the release.
* Commercial ROM, decompressed fonts/images, proprietary hardware wavetable firmware, recordings, caches, EEPROM files, and previous executable ZIPs are excluded. Original LICENSE/CREDITS and all earlier cumulative addenda are preserved.

---

## RE20 / R206 — Game Over sound allocator recovery and original weapon-HUD ROM Blitter reconstruction (2026-10-24)

**Baseline:** R205, with all prior frontend corrections and Marine/Alien first-frame weapon-introduction improvements intact.

**User-reported defects:** After a Game Over/new campaign, consecutive sound effects interrupt each other as if few voices remained. The HUD lacks original owned/unowned weapon display and current-weapon selection highlighting, despite existing game-state fades. User explicitly requires ROM reconstruction and both GCC/Clang executable releases.

**Sound root cause:** MAIN.S post-game `ProtectV(7)` reserves seven of eight voices; the hosted title-to-campaign route bypasses `InitSynt`, retaining this limit. `KillAll` alone does not restore the default. R206 calls the original allocator's `ProtectV(2)` at the title-to-campaign boundary. Six ordinary SFX voices then become available; `StartAla` retains its separate reserve-three logic. No sound descriptors, instruments, effect bytes or SFX triggering logic changed. Regression covers post-game seven-voice exhaustion → six playable effects → alarm reservation, with GCC and Clang builds.

**Original ROM HUD reconstruction:** Decompressed retail RDB.TEXT/RDB.DTA privately from the verified AVP.jag, followed weapon pointer tables at `$235DA`, located original 68000 set_avail/fade routines `$E8C4`/`$E9A0`, icon-descriptor conversion `$E978`, source copy/shading `$EAC4`, and two-pass unavailable weapon checkerboard `$EB52`. The twelve-plus-three original weapon records supply all per-species icon rectangles (see companion report). The original Blitter uses zero-transparent source shading via `B_IINC` and draws a two-pass alternating clear mask for unavailable icons, **not** a colored host overlay. The updated renderer now uses `cur_weps`, selection fade counters, and indexed ROM HUD pixels to render these effects. Predator cloak/medkit's independent previously-working brightness path remains intact.

**Production source changes:** `src/platform/pc/pc_main.c` (sound reset at campaign start), `src/jaguar/avp_gpu/software_renderer.c` (HUD indexed Blitter-effects composition), new `include/jaguar/avp_gpu/hud_weapon_icons.h` (source-backed rectangle/parity/brightness code). New `tests/test_hud_weapon_icons.c` and extended `tests/test_music.c`; `tests/run_tests.sh` calls the new HUD regression. No original gameplay, saved-game, audio clip, animation command, weapon selection, HUD palette data or title sequence changes.

**Build/verification:** strict Release GCC and Clang binaries built and executable; focused original SFX/HUD/species tests pass with both compilers; host frame-order tests pass; original ROM frontend startup verified on both builds; ZIP integrity and executable flags documented in release manifest. Interactive full restart and exact Jaguar HUD screen A/B across all weapons pending. Predator PX fade overlapping active-weapon selection may need separate ROM-hardware A/B; not asserted fully matching. Full detail, exact ROM address table, tests and verification boundaries in `R206_POST_GAME_AUDIO_AND_ORIGINAL_ROM_WEAPON_HUD_RECONSTRUCTION.md`.

**Carry-forward:** Original Jaguar behavioral fidelity remains the final standard. Never invent colors, scaling, algorithms or timings. Do not regress R202 Marine switching, R203 Alien switching, R205 font/title corrections, or functional saving. Every future release must contain GCC and Clang Linux executables, complete source, cumulative addendum, original author credits/licenses and integrity information; no diagnostic production code or bundled proprietary retail assets.


---

## R207 — Repaired R205/R206 menu-font regression (supersedes R205 font-stride conclusion)

# Alien vs Predator (1994 Atari Jaguar) — RE #20 / R207
## Repaired regression: main-menu text scrambled again

**Date:** 2026-10-24. **Production baseline:** compiled R206. **Scope:** exactly two host frontend glyph-source X stride expressions; no original Jaguar gameplay, audio, HUD, title artwork, input, or save changes.

### Original cartridge evidence (independently rechecked)

- Exact user's original retail `AVP.jag`: 4,194,304 bytes; SHA256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`.
- ROM FILES.DAT record **234**, GZIP at cartridge file offset **`$3EC03C`**, decompresses to 61,440 bytes, **320 × 96 × 16-bit CRY**, SHA256 `5b1b85764c9765070724d83762b0a37a2501235c82ae6573514aef8f3d391764`.
- The source brush has **10-pixel glyph ink width**, **11-pixel source glyph origin spacing**, and the original display glyph advance is **11 pixels**. The arithmetic `320 / 32 = 10` describes a hypothetical atlas layout, *not the observed spacing of the actual glyphs*. Some high-index codepoints are outside the source row and must remain safely clipped; widening the source or wrapping them into another row is not justified.
- Rendering the original private, decompressed font source with `source_x=(ascii-0x21 & 31)*11` makes the original strings **SELECT CHARACTER, RESTORE GAME, HIGH SCORES, CREDITS** legible. Sampling at `*10` produces the same scrambled/wrong-letter artifacts user reports. Neither source font nor rendered proprietary images are distributed.
- Historical **R180** had already made and verified this exact correction. **R205 reverted it**, replacing source stride 11 with 10 based on incorrect sheet-width division, and updated its tests to enshrine that incorrect assumption. R206 inherited the regression. This was a failure to cross-check cumulative prior findings; R207 explicitly supersedes the contradictory R205 font-cell conclusion. R205 background-coordinate work and R206 new HUD/audio functionality are unrelated and retained.

### Targeted production fix

`src/jaguar/avp_gpu/frontend_renderer.c`:

1. `fame_font_glyph`: restore `gx=(idx&31u)*11u`, keeping 10 source pixels per glyph and 11-pixel destination advance; preserve source bounds, species-colored original CRY conversion and original score row placements.
2. `title_menu_glyph`: restore the same `*11u` for source origins, preserving the existing menu-specific neutral-white ink, menu text layout, all original strings, title animations, fading and original source brush bytes.

Only those two production arithmetic expressions change (plus explanatory comments). **No game logic, sound, font asset content, original command scripts, R206 weapon-HUD code or R206 sound-voice reclamation changes.**

### Regression tests

`tests/test_frontend_renderer.c` fixture and assertions now sample font pixels at original 11-pixel source origins, with a dedicated `B` glyph left-edge test that fails if mistakenly sampled at x=10. Its test fixture also safely skips out-of-bounds high-index glyph source rectangles rather than inventing data there. R205's misleading synthetic test claiming the 32nd cell at source x310 was removed. The existing menu, MJP, Fame, Title, ROM-backed bitmap and other frontends tests remain in place.

### Checks performed

| Check | Result |
|---|---|
| Original retail ROM SHA and FILES 234 GZIP SHA | MATCH |
| Local display of original sheet: 10px vs 11px menu text | 11px LEGIBLE; 10px SCRAMBLED |
| Strict GCC Release build | PASS |
| Strict Clang Release build | PASS |
| Frontend renderer glyph/bitmap tests, GCC and Clang | PASS |
| Original MJP and title-menu control tests, GCC and Clang | PASS |
| R206 indexed weapon-HUD tests, GCC and Clang | PASS |
| Species weapon-cycle tests, GCC and Clang | PASS |
| R206 music/voice allocator regression, GCC and Clang | PASS |
| Verified retail-ROM startup under Xvfb with both binaries | PASS through original title/frontend; intentionally stopped after seven-second smoke run, code 124 |
| Interactive screenshot against original cartridge menu | NOT PERFORMED |

**Visual verification limit:** This conclusively resolves the ROM-backed glyph stride source mismatch; it is *not* proof that every title fade, logo, or text color now matches Jaguar hardware. R206's unresolved original-hardware comparisons remain open. The user should confirm R207 title text and Hall of Fame/save-slot lettering during live play.

**Distribution:** Complete source, both native Linux GCC and Clang Release executables (0755), cumulative addendum through R207, original author LICENSE/CREDITS. No commercial ROM, ROM-derived artwork/font, recordings, private research raster images, ROM cache, saves, diagnostics instrumentation, or older ZIPs are distributed.



---

## R208 — Source-preserving PC analog elevator input bridge (2026-10-24)

**Baseline:** compiled R207. **Issue:** Use plus analog forward/backward does not select adjacent lift sublevels; Use plus keyboard Up/Down does. Original `DOORS.S::do_lifts` consumes digital active-low FIRE_B and JOY_UP/JOY_DOWN, but PC analog movement omits its axes from the Jaguar digital pad. The original transition routine is correct.

**Correction:** host-side read-only facing-lift query matches the `DoorKeys()` chosen maze cell, facing side, and retail panel file ID; only at that lift with Use held does the analog forward axis map to ordinary Jaguar Up/Down input before `readpad()`. The existing per-user analog deadzone already applies. No input change elsewhere; no modification to original DOORS.S logic, movement formulas or other gameplay.

**Touched source:** `src/game/doors.c`, `include/doors.h`, `src/platform/pc/pc_main.c`, `include/pc/pc_input_routing.h`. **Tests:** extended `tests/test_levels_doors.c` (end-to-end source DoorKeys transition) and `tests/test_pc_input_routing.c` (direction, use/lift/mode gates and pad preservation).

**Build/verification:** strict Release GCC/Clang PASS; tests for elevator, input, analog aim, weapon HUD and frontend PASS both compilers; actual retail ROM frontend startup PASS both binaries with intentional 8-second timeout. **Live controller/lift test pending**. No ROM, source font images or copyrighted assets shipped.

**Carry-forward:** Weapon HUD selection/availability confirmed near-complete by user and preserved; Game Over audio allocator recovery and R202/R203 Marine/Alien presentation preserved. Title/intro/attract exact composition and menu color/position and pickup/access/jammed-door HUD messages remain on original-ROM audit list; avoid approximations. Detailed report: `R208_ORIGINAL_DOORS_ANALOG_ELEVATOR_INPUT_BRIDGE.md`. User-mandated GCC+Clang binaries, full source/addendum and credits included in every release.

---

## R209 — Original retail title/attract source geometry and display-list audit (2026-10-24)

- R208 unchanged *in all production sources*, preserving user-confirmed weapon HUD availability/equip highlights, Marine equip first-frame fix (R202), Alien rapid switching improvements (R203), original sound handling and R206 Game Over voice reservation correction, and R208 analog lift bridge. No unverified rendering offsets, shading, interpolation or menu typography changes.
- Audited original 4 MiB retail SHA256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`: title Alien FILES 205 = 96×40, Predator FILES 207 = 320×80, title background FILES 208 = 320×280; attract FILES 211/212/219/220/224/225/230 = 192×144 each. Recovered source `Make_TLi` uses distinct 320×110 and 320×82 OP buffer rectangles; their GPU destination packing has **not yet been reconstructed**. Directly resizing the JPEG into OP output is a remaining PC presentation assumption.
- The original `Do_Intro` sequence and CPU 8-VBL page-transition timing are known; exact GPU/OP per-frame still composition is not. Keep the old host presentation unchanged until original display-list behavior is understood.
- Comparing the actual supplied original title-menu recording confirms the menu uses a large typeface; an earlier suggestion to switch to the small `Show_Tex` font was unsupported. Leave the verified R180/R207 glyph source stride intact. Menu color behavior, title logos, attract scene transitions, pickup and door HUD messages remain on the worklist.
- Added offline-only `tools/audit_retail_frontend_assets.py`, which verifies the ROM and source JagPEG dimensions and never exports proprietary image bytes. This is *not* production instrumentation or a diagnostics build.
- **Mandatory release invariant:** even research checkpoints include fully compiled Linux GCC and Clang binaries, complete source, license/credits and updated cumulative addendum. Consult `R209_ORIGINAL_ROM_TITLE_ATTRACT_SOURCE_GEOMETRY_AUDIT.md` for evidence/limits.

---

## R210 — Original Jaguar MJP Intro/attract still aperture from retail 68000 code (2026-10-24)

**User-directed priority:** continue title/attract exact-original reconstruction from R209; preserve user-confirmed weapon HUD, R202/R203 weapon introductions, post-game audio and R208 analog elevator input. Include both Linux GCC and Clang executables plus complete source/addendum in every release.

**Original evidence:** The user's verified retail ROM `$003804` gzip program decompresses to 99,072 bytes at CPU `$008000`. Three independent MJP picture-object setups at `$01DF42/$01E056/$01E102` copy `High_Line` to Y; `$01DF4C/$01E060/$01E10C` add 16; `$01DF56/$01E06A/$01E116` write 144 height; `$01DF60/$01E074/$01E120` write 192 width; `$01DF6A/$01E07E/$01E12A` write X=18. Original `Make_New` converts Y to OP half-line YPOS; on NTSC VDB 28/High_Line 28 gives visible Y=30. Each of these fifteen instruction locations was confirmed against the decompressed actual retail program, not inferred from artwork size. Audit utility `tools/audit_retail_intro_op_geometry.py` performs those checks offline against user-supplied ROM.

**Change:** `frontend_renderer.c` formerly drew Intro stills and the Intro page-cross scene sample at host-selected bottom-centred X=64,Y=76. It now uses the original Jaguar bitmap object coordinates X=18,Y=30 in both paths, without altering pixel scale, any CPU MJP script/audio/transition timing, gameplay, controls, save/hud or the title menu/logo code. `test_frontend_renderer.c` was strengthened with first/last source-pixel and out-of-bounds assertions for static and active eight-tick transition states. The existing test's previously accumulated text layer is cleared with the original CLR event before testing placement. All untouched source and credits are retained.

**Verification:** See `R210_RETAIL_68000_MJP_ATTRACT_OP_APERTURE_AUDIT.md` and release test results. Source-backed placement corrected; **not a declaration of exact original attract GPU transition**, rendered title logos, menu/high-score text colors, pickup/jammed-door messages or full system visual fidelity. The original 8-VBlank OP transition microcode is not yet reconstructed; the host RGB crossblend remains provisional. The R209 source geometry and all historical unsuccessful approximations remain documented here to prevent repetition. No diagnostic/instrumented production build.

**R210 completed test results:** Strict Release `cmake --build -j4` GCC PASS, Clang PASS; `test_frontend_renderer` GCC/Clang PASS; original MJP CPU control test PASS; title automatic menu, weapon HUD icon and HUD-message, input routing, and species weapon cycle regressions PASS under both compilers. Original-68000 compressed-code audit PASS. Both ROM-backed Linux executables reached the retail frontend before the controlled seven-second timeout (exit 124 is expected for timeout, not a crash). No physical gamepad/interactive full intro comparison, full uninterrupted test suite or original Jaguar GPU pixel comparison was performed. Normal Linux desktop sound backends are absent under Xvfb; no sound subsystems were changed.

---

## R211 — Correct the shared original Jaguar 192×144 picture aperture in Escape and Game Over (2026-10-24)

**User request:** Continue exact retail title/MJP frontend reconstruction from R210; all releases **must** include strict GCC and Clang Linux executables, complete current source, full cumulative addendum and original credits/license. Preserve established user-confirmed weapon HUD availability/highlighting, Marine and Alien weapon-switch improvements, post-game sound allocation and analog Use + elevator movement. No diagnostics or speculative pixel/timing hacks.

**Root cause:** R210 corrected the original Object Processor X=18,Y=30,192×144 native aperture for Intro/attract *only*. The port still stretched the same original 192×144 files in Escape, Simulation Terminated and Base Explodes to the entire 320×228 display; the Escape eight-tick page-cross renderer also sampled from the incorrect full-screen region. The recovered original `Do_Intro`, `Do_Escap`, `Do_Lose` code routes these image pages through the same `$01DF2C` MJP picture transition; the original ROM program was independently checked at five actual caller instructions and the coordinate setup. Thirteen unmodified Jaguar JP80 picture headers match 192×144.

**Targeted correction:** One new shared frontend-only native-MJP-picture predicate applies source-backed X/Y aperture and unclipped source pixels to the four modes (`INTRO`, `ESCAPE`, `SIM_TERMINATED`, `BASE_EXPLODES`) in both still and transitional rendering. Source CPU control, original MJP page identities, original sound calls, phase increments, title logos/background/font, player HUD and game logic unchanged. Added ROM-offline opcode/assets audit and pixel-boundary frontend regressions for all additional modes and Escape cross transition.

**Verification:** `audit_retail_shared_mjp_aperture.py` canonical retail ROM SHA/program/header/original call checks PASS. Strict GCC and Clang Release builds PASS. Each compiler's MJP CPU, frontend raster, title menu, weapon HUD, HUD message, input and species weapon regressions PASS. Both binaries reached retail frontend under Xvfb using canonical original ROM; intentionally stopped with seven-second timeout, not runtime fault. Production diff limited to `src/jaguar/avp_gpu/frontend_renderer.c`; entire original `src/game`/sound/weapon/HUD/inputs byte-identical.

**Limits and next steps:** The original GPU/Blitter **eight-VBlank transition pixels** and title ALIEN/PREDATOR scaled intermediate buffer geometry remain unverified, as do full title timing/visual color match and pickup/door/access message presentation; do not claim 1:1 complete. No live Escape/lose original-hardware side-by-side playback completed. Keep source artifacts and completed/failed/history chain. Full research provenance and test scope: `R211_SHARED_MJP_PICTURE_OBJECT_ROM_AUDIT.md`. Every subsequent release must ship **both GCC and Clang executables**.


---

## R212 — Recover original retail Object Processor ALIEN/PREDATOR title logo source buffers (2026-10-24)

**User directive:** Continue Jaguar-ROM faithful title/attract work, preserving all confirmed weapon HUD ownership/highlight, Marine/Alien switching, sound-state restart, analog elevator and original sounds. EVERY release must contain **both compiled GCC and Clang Linux executables**, complete current source, cumulative addendum, credits and license. Avoid previous incorrect/guessed title transforms.

**Confirmed ROM finding:** MJP `Make_TLi` directly uses loaded GZIP FILES 236 at `$4BF40` and 237 at `$4BF44` for the two scaled OP logo objects; loaders are at original 68000 `$01BF92` and `$01BF82`. These original RGB16 buffers are **320×122** (ALIEN) and **320×76** (PREDATOR) with original transparency, distinct from the JagPEG FILES 205/207 wrongly drawn as those logo objects by R211. Original OP source apertures are 110 and 82 rows respectively. Exact original resource pixels were recovered *at runtime from the user's verified 4 MiB ROM*, not bundled or edited. See full technical report.

**Targeted correction:** Host asset loader now actually decompresses RGB16 FILES 236/237 to their mapped title object roles; frontend title and credits rendering draw those decoded buffers and use existing original CPU logo pose/scale, with bounded source-aperture sampling and zero-color transparency. The independent JagPEG resource roles remain loaded but do not replace the original logo object sources. Production diff = two frontend/GPU source files only; original game, sound, weapon, HUD, input, saves and timings untouched. New source-layout synthetic regression and original ROM opcode/buffer auditor added.

**Testing:** Verified source ROM SHA and 68000 loader/pointer opcodes, precise GZIP resource sizes and native ink bounds; both strict GCC/Clang CMake Release builds PASS; all 11 focused preservation/frontend tests PASS under both compilers; GCC and Clang retail-ROM Xvfb boot reached original frontend, externally terminated after 7s. Test scope is source/layout and boot, not hardware cycle-exact pixel parity, entire gameplay, physical gamepad, or full-suite tests. Both executables packaged mode 0755; complete source, credits, license and cumulative addendum included.

**Still unfinished:** OP fractional scale stepping, exact handling of source height 82 with only 76 allocated rows, title layer/fade/menu coloration and temporal fidelity, eight-VBlank GPU picture transitions, pickup and access/jammed door messages. R212 cannot be called 1:1 until independently verified. Treat FILES 236/237 binding as verified and prior JPEG stretching as a failed substitute permanently superseded. See `R212_RETAIL_TITLE_LOGO_RGB16_OP_BUFFER_RECONSTRUCTION.md`.

---

## R213 — Original retail Jaguar title SCBITOBJ fractional vertical remainder (2026-10-25, RE #21)

**Baseline/authority:** Full R212. Canonical private retail 4 MiB `AVP.jag` SHA-256 `b31ca5c2415881ce50d0c076d327297547214a6240f0058b0f225a74f7ce440b`. Original executable offset `$3804` -> 99,072-byte decoded 68000 program. Verified MJP `Update2` phrase code at CPU `$01E752` and `Update` at `$01E7EE`: both load the source-backed VSCALE and add `$20` to form the third OP phrase's initial vertical REMAINDER. TOM SCBITOBJ decrements REMAINDER by `$20` per displayed scanline, advancing source rows while repeatedly adding VSCALE when REMAINDER is less than `$20`; source HEIGHT is a **source-line** count, not a destination-height fixed bitmap. The prior R212 `sy=y*source_height/output_height` substitution was not this original OP algorithm.

**Correction, frontend only:** Title ALIEN/PREDATOR scaled object sampling in `src/jaguar/avp_gpu/frontend_renderer.c` now uses the verified original 3.5-format vertical source-row remainder/writeback. Source-backed title pose width and horizontal scale calculation were already exact for 320-wide RGB16 sources; other MJP scenes and gameplay renderer unchanged. At final ALIEN scale12, the source 110-row aperture generates **43** lines and selects first rows `0,0,2,5,7,10,13...109` rather than R212's 41-line proportional sampling. PREDATOR's original source aperture 82 / allocation 76 mismatch stays safely clipped; unallocated surrounding RAM contents remain unknown. No invented fade/filter or extra source rows.

**Validation:** Offline SHA-checked retail-ROM opcode and 48-state title-scale recurrence audit (`tools/audit_retail_title_op_scale.py`) PASS. Frontend synthetic source-row index tests across all 32 ALIEN Update phases PASS with GCC/Clang; the original R212 renderer **fails** the new regression. Strict GCC and Clang Release builds PASS, each with `-j4`. Eight focused frontend/MJP/HUD/input/weapon/cocoon regressions PASS under both compilers. Both retail-ROM-backed executables boot to frontend under Xvfb and independently detect all 240 FILES records, externally stopped after seven seconds (timeout 124; not a process crash). Entire full sequential suite was attempted but did not finish within tool execution window; the previously missing `AreaAmpDamage` linker external in the `test_alien_real_hits` fixture was supplied solely in that isolated test file (actual collision/AMP gameplay code unchanged). **No full-suite claim** or real Jaguar GPU/OP visual A/B claim.

**Remaining and preservation:** See `R213_RETAIL_TITLE_OP_VERTICAL_REMAINDER_AUDIT.md`. Keep original asset role FILES 236/237, original gameplay/AI physics, complete save/controls, weapon HUD ownership/selection, Marine/Alien equip, audio loop/restart, analog elevator input, all attributions and complete project addendum. Continue with original OP list publication/scale/memory fetch and title eight-VBlank GPU transition, menu/fame colors and pickup/door HUD messages; remove host substitutes only with proof. No original ROM/graphics/audio or diagnostic patches redistributed. Release includes current complete source + both GCC and Clang Linux executable builds mode 0755 + notes + cumulative history, no prior release ZIPs.


## R214 — Retail 68000 MJP eight-VBlank CPU Object Processor position audit (RE #21)

- Original canonical AVP.jag matched SHA-256. A new standalone source-side audit matched 22 instruction groups and three branch targets in the original `$01DF2C..$01DFE2` 68000 routine. D5 initializes once at zero, rebuilds the native 192x144 picture OP at Y=High_Line+16 and X=18+4*D1 each step, calls `Make_New`, and calls `One_Tick` exactly eight times. The loop BNE reenters at `$01DF2E` so D5 is not reinitialized.
- Mode `$04BED4` determines D1: +1 chooses D5, -1 chooses signed bounded 24-D5 using `$04BED8/$04BEDC`, all other modes choose 10. Eight-position examples and complete opcode provenance are in `R214_RETAIL_MJP_EIGHT_VBL_CPU_OBJECT_AUDIT.md`.
- The existing PC page-cross renderer does not use these CPU-created Object Processor X positions; it draws a hosted RGB16 crossblend. This is an identified presentation-fidelity gap, but original GPU intermediate image writes, actual RAM mode values per scene, and OP list publication are unverified. **Do not replace this with a guessed slide effect**. Reconstruct the GPU+OP phases and verify against authentic captures first.
- R214 adds only `tools/audit_retail_mjp_transition_cpu.py`, research notes, verification record, and this cumulative history. **No original gameplay, C runtime, rendering, sound, controller, settings, save format or menu changes.** Source-backed research-only release; the new code runs offline and does not instrument production. Strict GCC and Clang Release builds, focused regression and ROM boot evidence are listed in `R214_VERIFICATION.md`. Keep all RE #20 working HUD, Marine/Alien weapon presentation, analog elevator routing, R213 title scaling, graphics resources and history.

## R215 — Original 68000 MJP transition GPU-launch/OP-completion recovery (RE #21, October 26 2026)

**Nature of revision:** original-ROM research tool, verification and cumulative handoff only, starting from R214. No production files or original 10-Hz gameplay/presentation timing modified. In contrast to the R214 partial first-eight-VBlank CPU analysis, the actual original routine continues through `$01E158`, launching and waiting for the GPU before return. At original CPU `$01DFE4..$01E03F` it populates Jaguar GPU command buffers `$7F80`/`$7FA4`, source buffers `$04BE10`/`$04BE14`, progress `$7FB4` and GPU start registers `$F02110/$F02114`. At `$01E094..$01E150` it repeatedly rebuilds the OP picture geometry from GPU progress and checks `$7F80==2`; `$01E152` negates the `$04BED4` direction. These are source-backed mechanics **not yet present** in the current hosted 8-tick MJPS shortcut, and they are not license to add guessed frames, alter game simulation or invent a visual transition.

Original RDB.DTA at RAM `$020300` contains CROSS GPU image at `$02B828` (1,488 bytes), CROSSX at `$02BE00` (1,824), FADEIN at `$02C528` (1,288). All image hashes match the previous recorded GPU preservation oracles. The MJP scene-loader at original CPU `$01D838` expressly loads CROSS through `$01C380` -> `$008940`. The four original RGB16 fraction masks inside CROSS were independently verified, without distributing the commercial images. The offline `tools/audit_retail_mjp_gpu_handshake.py` checks canonical SHA, original gzip program/data lengths, 43 CPU instruction blocks, six branch targets, 13 static MJP parameter writes, image headers, program SHA hashes and masks. See `R215_RETAIL_MJP_GPU_HANDSHAKE_AND_PAYLOAD_AUDIT.md` and `R215_VERIFICATION.md` for exact evidence and test/build coverage.

**Open:** finish instruction-level GPU CROSS dataflow and buffer addresses, faithful non-simulation OP publication, hardware pixel/sync comparison; then and only then replace the host-authored RGB16 page-cross approximation. Preserve all R202–R214 corrected weapon visuals, HUD, menus, sound, input, title buffers, credits, assets and original 68000 game logic. No diagnostic patches or commercial game art/ROM in releases. Every release includes full history and fresh GCC+Clang native builds.

## R216 — Original CROSS GPU instruction/dispatch/packed-color kernel audit (RE #21, October 26 2026)

**Purpose:** Continue after R215's source-backed original CPU GPU-launch/completion handshake without adding an arbitrary host fade or advance of the original game's 10-Hz simulation. The original 1,488-byte CROSS image at Jaguar GPU `$F03000` from retail RDB.DTA `$02B828` was authenticated again from the private original `AVP.jag`. An offline 16-bit Jaguar RISC decoder confirms **576 executable instructions**, 17 embedded packed 32-bit dispatch pointers (34 data words), four padding words, low-word-first `MOVEI` immediate encoding, and branch/destination boundaries. The embedded 17-way table at `$F03538` points to separate packed-RGB16 stages `$F03170..$F03424`; GPU writes progress to `$7FB4`, completion `$7F80=2`, and performs original Blitter setup and GPU stop. Those stages are GPU work fragments, not 17 CPU VBlank updates. The CPU's earlier eight `One_Tick` calls remain distinct.

**New verifiable arithmetic:** `tools/audit_retail_cross_gpu_dispatch.py` runs the actual original blend-kernel instruction subset against two synthetic 32-bit packed RGB16 input words, verifies all 17 stage outputs, checks original source-copy and destination-copy endpoints, masks and exact pointer table. Stage 7 contains sequential shifts that a naive host `/16` fraction algorithm does not model literally; this is *not* permission to change production pixels absent correct original GPU source/target buffer and OP publication semantics. See `R216_RETAIL_CROSS_GPU_INSTRUCTION_AUDIT.md` for all 17 stage outputs and hardware addresses. External ISA authority: Atari Jaguar Tom & Jerry RISC reference, https://asterick.github.io/jag-docs/reference/risc-instruction-set.html .

**Scope/limitations:** only offline research script and documentation changed; every R215 production `src/`, `include/`, tests, original gameplay, renderer, sound, controls, F12 and save file is untouched. The full Jaguar GPU/Blitter/OP transition is NOT emulated; no capture-verified pixel or audio parity claimed. No diagnostics/instrumentation code added to production. R216 compiler, focused regression, ROM boot and archive verification scope is in `R216_VERIFICATION.md`. Continue by reconstructing Blitter writes, memory plane selection/ownership, GPU pipeline and OP VBlank list publication, then compare actual matched Jaguar captures, *before* replacing hosted eight-tick crossfade. Maintain full cumulative source+GCC+Clang executable release policy, original attribution and no redistributed commercial resources.

## R217 — Original CROSS GPU Blitter transfer, scratch-region and alias reconstruction (RE #21)

Research-only successor to R216. Original verified `AVP.jag` CROSS 1,488-byte GPU payload contains three adjacent 640-byte local scratch buffers at `$F03880/$F03B00/$F03D80`, completely occupying GPU RAM through `$F03FFF`. The explicit `$8000` destination offset is the Jaguar GPU RAM 32-bit write-only hardware alias used by the Blitter (documented by Atari and MAME). At GPU `$F0357C..$F035CA`, the original instruction sequence programs ten Blitter registers in exact order: A1_BASE, A1_FLAGS, A1_PIXEL, A1_STEP, A2_BASE, A2_FLAGS, A2_PIXEL, A2_STEP, B_COUNT, B_CMD. It reads the shared flags from `$7FB0`, sets `B_COUNT=(1<<16)|R1` (one outer loop, 192/320 inner-loop pixels), and issues source-replacement command `$01800601`. Mode `$7FAC` values 2/4/7 select 192; all others select 320. Four indirect R29 Blitter calls are present with distinct R18 returns and original idle-poll loops. The packed RGB16 arithmetic remains separately executed by the 17-way GPU dispatcher proven in R216.

New standalone original-GPU-subroutine evaluator `tools/audit_retail_cross_blitter_transfers.py` checks all ten register writes from authentic instruction bytes for 18 synthetic input scenarios and the four call sites. Strict GCC and Clang Release builds and 20 focused regression runs pass, with compiled executable hashes identical to R216. **No production game source was modified.** The `$7FB0` actual runtime flags, entire Blitter DMA/pointer evolution, per-VBlank GPU/OP publication and displayed pixels remain unproven; the existing host visual crossblend must not be called 1:1 or replaced with another guess. See `R217_CROSS_GPU_BLITTER_TRANSFER_AUDIT.md` and `R217_VERIFICATION.md` for the audit and preservation boundary. Continue preserving all existing original gameplay, R202–R216 fixes, saved games, rights/credits and Linux release packaging.

## R218 — Original CROSS GPU row-buffer source/destination mapping (research only)

R218 extends the R217 helper-level Blitter audit by interpreting actual 68000 low-RAM parameter instructions and GPU dual-register-bank control flow, condition/delay slots, and all four original Blitter call setups before and immediately after the proven R216 per-word kernel. The three GPU RAM scratch planes are loaded in this order: CPU D6 row y to `$F03D80`; CPU D7 row y to `$F03B00`; CPU D6 row y+1 to `$F03880`. Following RGB16 processing, the fourth call copies the `$F03D80` result to the CPU-provided output buffer address from `$7F88`, at destination row y. This is verified across six original scene-mode values and two synthetic flags values; the actual runtime flags `$7FB0`, DMA stride/format, GPU cycles and OP publication remain unknown. The original C game and PC video/audio/input/save implementations are unchanged. See `R218_CROSS_GPU_ROW_BUFFER_PIPELINE_AUDIT.md` for exact CPU/GPU registers and verification boundaries. No claims of completed visual parity are made.


## R219 — Retail flags write recovery and Blitter row geometry (2026-10-26)

Original Jaguar retail CPU instruction boundaries `$01D746`, `$01E8A0`, `$01FA5A`, `$01FED8` write `$00003C20`/`$00004220` to short absolute `$7FB0`; `$0130C0`, `$013152`, `$0131CE` clear it for other GPU setups. The shared MJP initializer at `$01D740`, reached by the direct JSR from `$01D846`, writes 0x3C20. This resolves R218’s unknown flags *initializer*, but not all possible dynamic control flow. Atari Blitter FLAGS semantics prove 16-bit, contiguous, phrase-mode rows of 192 and 320 pixels (384 and 640 bytes). An original-instruction GPU-register test plus synthetic byte-address copies verifies scratch and final-writeback geometry without claiming real GPU arithmetic, DMA timing or OP presentation equivalence. No runtime source modified; R218 binaries remain a valid runtime baseline. Complete detailed ROM evidence and boundaries: `R219_CROSS_BLITTER_FLAGS_AND_ROW_GEOMETRY_AUDIT.md`.

## R220 — Original CROSS GPU complete-row kernel execution audit (2026-10-26)

Research-only successor to R219, preserving its exact production code and Linux behavior. New independent `tools/audit_retail_cross_gpu_full_rows.py` authenticates the original 4 MiB retail ROM, 68000 Blitter flag initializers, CROSS GPU dispatch instructions and earlier original GPU Blitter transfer registers. Executes each of the original 17 color routines as a full RISC **word loop**, including original 32-bit half-row counter, `SUBQ`/conditional branch, both scratch-pointer four-byte increments (one in the jump delay slot), and in-place processing of GPU scratch `$F03D80` while reading `$F03B00`. Three earlier input transfers and final scene-buffer writeback are checked against original register-derived geometry with synthetic arrays. Six test-only mode/flag combinations × 17 phases = **102 full synthetic row loops and 13,056 32-bit word results**, byte-for-byte matching the independent R216 original single-word instruction emulator. Lookahead scratch `$F03880` is not consumed by the isolated blend word loop.

No claim of actual hardware Blitter bus cycles, runtime mode pairing across all CPU callers, `$7FB4`/`$7F80` timing, real Jaguar OP list publication or full visual equivalence. The hosted picture crossblend is still unverified; no speculative production changes are permitted. Detailed primary evidence: `R220_CROSS_GPU_FULL_ROW_EXECUTION_AUDIT.md`. User-confirmed weapon HUD, Marine/Alien equip, audio loops/reset, analog elevator control, gameplay, MJP CPU and all original graphics/resources remain unchanged. Build/test status: `R220_VERIFICATION.md`. Future releases continue complete source, GCC and Clang Linux executables, original licensing, cumulative history, and no redistributed ROM/previous ZIPs.

## R221 — Original CROSS GPU stage/VBlank/OP pointer synchronization audit (2026-10-26)

Original-retail instruction checkpoints establish CROSS GPU `R20=1` through 16 dispatch, 144 processed source rows per stage (2,304 GPU row-loop iterations, not VBlanks), source phase entry at `$F030DA`, GPU `$7FB4` progress publication, and completion `$7F80=2`. Only stage 1 executes the special `$7FA4` scene-buffer pointer swap. GPU clears `$7FA8` and waits for a nonzero VBlank acknowledgment between processing stages; original 68000 `One_Tick` at `$01E15A` uses the same shared wait word and three MJP OP/list CPU paths write the acknowledgment value 1. The CPU's original `$01E094..$01E150` update loop consumes GPU progress, uses `$7FA4` as the bitmap source pointer in its temporary OP record, calls `Make_New`, and loops until GPU completion. These are linked **data/control dependencies**, not a completed pixel-by-pixel OP presentation reconstruction. Hardware bus arbitration, CPU/GPU scheduling, list activation and frame-visible buffer contents still require original execution traces. New standalone offline audit `tools/audit_retail_cross_gpu_publication.py` verifies 14 68000 opcode groups, 45 GPU instruction checkpoints, branches and source-derived phase arithmetic. The R220 renderer, original gameplay and all production tests/source files are unchanged. Detailed evidence: `R221_CROSS_CPU_GPU_OP_SYNCHRONIZATION_AUDIT.md`; runtime build/test scope: `R221_VERIFICATION.md`.


## R222 — Original Jaguar OLP, list-copy staging and GPU wake-up audit (2026-10-27)

R222 authenticates the fixed retail TOM Object List Pointer: original CPU `$01D7BC..$01D7D1` word-swaps `$7548` and writes `$75480000` to `$F00020`. Mutable original OP object records are separately kept at `$04FC00` and copied to `$050C00`. The three original list-copy entries perform 6×4 longs (patch record 2 with GPU `$7FA4`), 8×6 longs plus a 6-long tail (no `$7FA4` patch) and 10×6 longs (patch record 0); their CPU instruction paths all write `$7FA8=1` only after staging. New retail-SHA-verified offline instruction audit checks 28 opcode groups and synthetic source/destination phrase copies; it does not claim VBlank IRQ scheduling, actual original RAM PRE_LIST contents, OP scanline fetch timing, or pixel-perfect visible outputs. The prior hosted MJP crossfade and every working production system remain unchanged. See `R222_ORIGINAL_OP_LIST_PUBLICATION_AUDIT.md` and `R222_VERIFICATION.md`.


## R223 — Original PRE_LIST construction and VBlank interrupt selection (2026-10-27)

Retail original 68000 code installs ISR `$91B6` at vector `$0100` and uses callback `$2EE80` to select frontend list-update jobs. If absent, it writes a STOP phrase `(0,4)` at `$7560`. The original PRE_LIST builder at `$9210` emits two branch phrases at `$7548/$7550` targeting `$7558/$7560`, then STOP `(0,4)` at `$7558`. The already-verified TOM word-swapped OLP points at `$7548`. Six frontend callback installation instructions select `$1BEC2/$1E804/$1E4D0/$1E34A`, linking the original 6/8/10-record stage copies to VBlank IRQ dispatch. A new read-only offline audit checks 39 exact retail 68000 instruction groups and six PC-relative branches. This does not prove particular scanline timing, hardware contention, or displayed frame equivalence; do not change the host RGB crossblend until original TOM/GPU output is established. All R222 production source, working gameplay and control features remain unchanged. See `R223_PRELIST_VBLANK_INTERRUPT_AUDIT.md` and `R223_VERIFICATION.md`.


## R224 — Original PRE_LIST branch predicate / video aperture proof (RE #21)

- Direct original retail ROM checks of 44 unique 68000 opcode groups establish the exact `$927A` branch packing, `$9210` two-object PRE_LIST builder, `$9308` STOP record, and `$90E0` SetScreen VDB/VDE storage. Unlike R223's historical static dictionary, the R224 audit has no overwritten instruction-address keys.
- Decoded `CC=1` means `YPOS > VC` for both branches: VDB/$7558 STOP first, VDE/$7560 dynamic list second, then $7558 STOP. Verified native NTSC 28..508 half-lines (240 noninterlaced scanlines) and PAL 44..604 (280 scanlines). The fixed OLP remains word-swapped $7548.
- Authentic CPU-memory phrase pairs for NTSC: `$0000000E/$AB0040E3` and `$0000000E/$AC004FE3`; for PAL: `$0000000E/$AB004163` and `$0000000E/$AC0052E3`. All 11-bit even VC scanline cases and four boundaries tested per configuration.
- Production gameplay/render/audio/input/save code untouched; no new visualization approximation. Full hardware OP/GPU bus timing, exact VBlank frame sampling, and the visible CROSS transition remain unverified.
- Reference: `R224_PRELIST_BRANCH_OBJECT_CONDITIONS.md`, read-only script `tools/audit_retail_prelist_branch_conditions.py`. Do not ship commercial ROM or original art. R223 cumulative history preserved in its prior file.


## R225 — VBlank callback identity, no-op and wake semantics (RE #21, 2026-10-27)

- Original ROM at `$1BE00` installs callback `$1BEC2` into `$2EE80`; the entire callback body at `$1BEC2` is `RTS`. The next instruction at `$1BEC4` is **outside** the callback, not a hidden buffer-list action. This directly rules out an unconditional list-copy interpretation for that particular frontend callback.
- Original VBlank ISR `$91B6` increments `$2EE84`, clears wake word `$2EE88`, calls non-null `$2EE80` target, then acknowledges IRQ. `One_Tick` at `$91F6` uses `STOP #$2000` and loops until the wake word clears; it does not itself publish object-list pixels.
- The known original frontend installs target `$1BEC2`, `$1E804`, `$1E4D0`, `$1E34A`, `$1E4D0`, `$1E34A`, and each real list writer's `$7FA8` acknowledgment occurs after its copy. A **null** callback invokes fallback STOP `(0,4)` at `$7560`, distinct from the installed **no-op** callback.
- New offline `tools/audit_retail_frontend_vblank_callback_lifetimes.py` authenticates the retail ROM and 37 disjoint original CPU opcode windows, verifies branch targets and immediate callback operands without changing gameplay or instrumentation. Static source proof does not establish exact scanline bus timing, GPU DMA completion, or final CROSS transition pixels. The host visual approximation remains uncorrected pending that evidence.
- All prior code and hardware findings through R224 remain preserved. Detailed proof `R225_RETAIL_VBLANK_CALLBACK_AUDIT.md`; compiler/regression scope in `R225_VERIFICATION.md`. Copyrighted ROM and assets excluded.

## R226 — Original frontend callback mode chain expanded (RE #21, 2026-10-27)

- The R225 six-site callback inventory was a valid *scoped* inspection, but a wider original 68000 audit recovers ten MJP frontend direct callback installs: pre-dispatch `$1BE00` no-op `$1BEC2`, mode 0 `$1BFF2` ten-record `$1E804`, mode 1 `$1C08C` eight-record `$1E4D0`, mode 2 `$1C130` six-record `$1E34A`, mode 3 `$1C1C0` eight-record, and modes 4–8 `$1C25A/$1C29A/$1C2DA/$1C31A/$1C35A` six-record. The four newly recovered instruction sites are `$1C29A`, `$1C2DA`, `$1C31A`, `$1C35A`.
- Nine retail `CMPI.L`/`BNE.W` cases for `$7FAC` modes 0–8 have original branch displacements verified, including the after-mode-8 return path. Direct following JSR call targets are verified where present; mode 3 instead has a conditional.
- The original 68000 program contains 20 matching direct immediate writes to callback slot `$2EE80` (ten MJP, ten elsewhere), two matching copies from `$2EF40`, and three matching `CLR.L` writes. These are encoding-specific inventories, **not** proof against other indirect writes or of dynamic VBlank callback lifetime.
- New read-only `tools/audit_retail_frontend_callback_routes_r226.py` confirms these facts against the user's original canonical 4 MiB cartridge without shipping assets or altering runtime instrumentation. The precise original GPU/OP publication cycle and visible intermediate CROSS frames remain unverified. No rendered crossfade is claimed 1:1, and no visual correction is invented. All R225 production source, headers, tests, sound, weapon/equip HUD, controls, saves and behavior are preserved.
- See `R226_RETAIL_FRONTEND_CALLBACK_ROUTE_AUDIT.md` and `R226_VERIFICATION.md` for test evidence and limitations. Keep original rights notices and full current-source/GCC/Clang executable ZIP policy.


## R227 — Original MJP dispatch callback handoff and common-return verification (2026-10-27)

Verified a separate no-op initializer (`$1BE00`, callback `$1BEC2`, then `One_Tick`) and frontend mode-entry (`$1BEC4` writes mode `$7FAC`, then `One_Tick`) using the original canonical retail 68000 program. All nine comparisons of modes 0–8 have verified failed-test branches, callback installation operands and successful-case `BRA.W` to the **common return at `$1C36E`**. This establishes no ordinary success-path fallthrough into the next callback installer. The mode-3 shortcuts at `$1C18C/$1C1A6` converge on the eight-record handler installer at `$1C1C0`; a post-install byte conditional rejoins at `$1C1FA` before `JSR $1C4E0`. Static branch and wait boundaries do not establish the runtime interrupt count or the actual TOM scanline when a list becomes visible. New read-only, SHA-authenticated tool: `tools/audit_retail_frontend_dispatch_handoff_r227.py`, and detailed proof/limits in `R227_RETAIL_FRONTEND_DISPATCH_HANDOFF_AUDIT.md`. All prior production gameplay and PC host behavior remain unchanged, including the unverified host CROSS picture blend. Strict compilation, ROM boot and regression scopes belong to `R227_VERIFICATION.md`. Preserve cumulative history, full source plus GCC/Clang Linux releases, copyrights and the no-diagnostic/no-approximation rule.


## R228 — Original timer-wrapped VBlank callback lifetime and chaining (2026-10-27)

Original authenticated retail 68000 opcodes prove that timer installers `$009A5C/$009A80` **wait for a prior timer**, save the existing `$2EE80` VBlank handler in `$2EF40` when a nonzero countdown is requested, and install temporary timer callbacks `$009ACA/$009AF6`. Both temporary handlers reach common tail `$009B24`, which invokes the saved non-null callback with `JSR (A0)` at `$009B2E`, then returns. On timer expiration, the previous `$2EE80` handler is restored from `$2EF40` by original writes at `$009AE2/$009B14`. Thus timing and OP-list publication can coexist during an original mode-specific wait; do not model timer replacement as suppressing the prior list writer. Mode 1 installs eight-record writer `$01E4D0`, calls the wait helper, starts timer B and waits again; mode 3 similarly installs eight-record writer then starts timer B. Timer A has three direct retail call sites. The mode dispatcher executes `One_Tick` **before** installing a new mode handler. New read-only exact-opcode/branch checker `tools/audit_retail_frontend_timer_callback_chain_r228.py` passes against the original ROM. Full hardware interrupt-cycle ordering, GPU/TOM contention and visible 16-stage CROSS parity remain unknown. Production renderer/gameplay/sound/controls/saves unchanged; reference `R228_RETAIL_FRONTEND_TIMER_CALLBACK_CHAIN_AUDIT.md` and `R228_VERIFICATION.md`.


## R229 — Original JERRY DSP RAM fade word, original CPU arithmetic and frontend callsites

A new authenticated-retail-ROM checker (tools/audit_retail_frontend_dsp_fade_word_r229.py) verifies all 13 aligned absolute operand references in the original 99,072-byte 68000 program to JERRY DSP RAM `$F1BB40`: six writes of `$7FFF`, two writes of zero, one `CLR.L`, two reads and two callback updates. This memory word is not a hardware clock register. Original callback `$009ACA` subtracts a stored count and saturates to zero on a negative signed 32-bit result; callback `$009AF6` adds the stored count and saturates to `$7FFF` when the low 16-bit signed result becomes negative. All five direct installer calls pass original step `$FA` (250): three decreasing and two increasing. From known start values `$7FFF` / 0 each direction reaches its clamp after 132 callback invocations, **not** independently measured seconds. Frontend mode 3 explicitly clears the word before one increasing fade. Both callbacks continue chaining the previously installed VBlank callback (R228). Original literal locations, callsites and ROM hashes are in `R229_RETAIL_DSP_RAM_FADE_WORD_AUDIT.md`. No production code was changed; the DSP-side sound interpretation, real-hardware audible result, exact runtime IRQ/VBlank cadence and TOM visible-frame parity remain unverified. Do not infer a universal volume curve or introduce speculative audio/gameplay fixes.


## R230 — Original retail FullSynth DSP $F1BB40 stereo master-gain audit (27 October 2026)

- Original authenticated 4 MiB retail `AVP.jag`, decompresses to 99,072-byte 68000 image; original DSP loader descriptor at mapped CPU `$00B088` gives DSP load address `$F1B000` and length 2,952 bytes. The embedded image SHA-256 is `5ce1a2bdb193675eec2c73936e52b05fa82f8156c7a742c4b87200f1d9d1db7e`.
- Verified original DSP instruction order: `$F1B100/102` first shifts completed stereo channel accumulators; `$F1B104` loads immediate `$F1BB40`, `$F1B10A` dereferences that address; `$F1B10C/10E` multiplies both channels by its signed low 16 bits; `$F1B110/112` performs the final shifts. This confirms the CPU fades R228–R229 change the common DSP master gain, not a hardware clock.
- The existing hosted `fullsynth_host.c` and `music.c` already implement signed low-16 master-volume multiplication in the same phase after voice summing; no new production behavior needed or modified. Original 132 callback-step fade established in R229 remains unchanged.
- New standalone `tools/audit_retail_dsp_master_gain_r230.py` checks ROM, CPU, DSP image hashes, original instruction fields and signed synthetic gain arithmetic. No original bytes, wave ROM, recordings, saves or diagnostic production patches shipped. Strict GCC+Clang and test outcomes: see `R230_VERIFICATION.md`.
- Still unresolved: exact DSP audio ISR/DAC timing, hardware wave ROM and audio parity, complete CROSS GPU/OP display scheduling and native live 1:1 A/B. Preserve R97–R229 working components, original source attributions and historical addenda.

## R231 — Comprehensive original-ROM audit sweep and JERRY serial output (27 October 2026)

- Ran all **22 existing R230 retail-ROM-only audit scripts**, individually against the independently hashed retail `AVP.jag`: all PASS, including CROSS GPU/Blitter/CPU/OP publication and the previous original callback, JERRY gain and fade investigations. This is broad instruction-level and synthetic verification, **not** a true GPU/DSP hardware timing emulator or entire gameplay proof.
- Added `tools/audit_retail_jerry_serial_output_r231.py`: verified CPU `$0097B0/$0097BA` reset serial SCLK/SMODE, `$009840/$00984A` initialize `$F1A150=$13` and `$F1A154=$15`, DSP `$F1B072/$F1B078` setup serial transmit base `$F1A148`, mixer `$F1B114/$F1B120/$F1B124` buffers the processed stereo pair in `$F1BA10` output ring, and DSP `$F1B59E/$F1B5A4..$F1B5B2` loads two ring entries and sends them to `$F1A148/$F1A14C` in sequence. Original `$F1BB40` shared output gain remains verified separately by R230.
- Original serial divisor plus a **host-assumed** 26,590,906 Hz system clock yields nominal **20,774.1453125** samples/sec: host 20,774 Hz matches nominally, not certified exact real-hardware clock, IRQ or DAC. Jaguar register documentation mixes DAC-view and I²S-view channel names; use address and original stores as source of truth. Existing `host_wave_rom_exact=0` means the DSP waveform-ROM fidelity remains an explicitly open task.
- All production source and tests retained unchanged. The specific GPU/OP CROSS scanline and audio output timing remain unproven, so no substitute fades or speculative game patches were introduced. See `R231_ROM_PC_FULL_SWEEP_AND_JERRY_SERIAL_AUDIO_AUDIT.md`, `R231_VERIFICATION.md`, the cumulative addendum through R231 and fresh GCC+Clang archives. Preserve original creators, licenses and legal user-owned ROM boundary.

## R232 — Comprehensive original-ROM / PC sweep and DSP boot + IRQ-vector separation (27 October 2026)

- All 23 prior authenticated, original instruction-level retail-ROM checkers rerun and passed. New, 24th `tools/audit_retail_dsp_interrupt_vectors_r232.py` proves the retail 68000 `DSP_PC=$F1B000; DSPGO=1` startup sequence and the embedded FullSynth's DSP boot jump `$F1B000→$F1B034`, serial/I²S interrupt vector `$F1B010→$F1B596`, and distinct Timer 1 vector `$F1B020→$F1B5EE`. The serial vector directs the source-verified ring-to-transmit stereo path, not the Timer 1 routine. Atari DSP hardware docs corroborate vector identity, but no hardware IRQ cadence or audio parity is asserted.
- Full GCC/Clang regression testing must be sequential because a parallel attempt collided on existing shared `/tmp/test_*` outputs. One known architecture guard still rejects the X11-side PSVO pre-copy of displayed high-resolution world pixels before Jaguar-owned SaveOvers; working pause/OP behavior is preserved and failure remains visible.
- No production src/include/tests/build-definition change, no game/audio/rendering substitute, and no diagnostic patch. For checks, preserved executable hashes, complete build/test results and remaining original-hardware parity debt, see `R232_ORIGINAL_ROM_PC_FULL_SWEEP_AND_DSP_VECTORS.md` and `R232_VERIFICATION.md`. Preserve authentic Jaguar source as specification, historical addendum, rights notices, four-job compiler policy, full-source GCC/Clang native release, and separately owned commercial ROM.

## R233 — Accelerated full sweep: original JERRY Timer1 score-descriptor path and parity closure gates (2026-10-27)

- All **25** original-ROM research checkers pass, including newly authored `tools/audit_retail_jerry_timer1_music_r233.py`. The original 68000 resets Timer1 pre/divider at `$97A0/$98BA`, writes descriptor `+0x10` to divider `$F10002` and `+0x12` to prescaler `$F10000` at `$9A26/$9A2E`, while the original DSP contains its own Timer1 rearm and distinct Timer1 sequencer ISR. The checker covers all raw 68000 timer register literals including non-code table data; the existing host decoder agrees on descriptor field order and the `(pre+1)*(div+1)` ratio. No exact IRQ phase/sample assertion.
- Source comparison establishes that title/select/high-score transitions still contain explicit 40-/188-/10-VBlank **host video timing approximations**, whereas the original CPU master-volume fades invoke 132 callback steps. They are different subsystems: neither may replace the other by guess. The recovered CROSS GPU/Blitter/TOM instructions have not yet yielded scanline-accurate visible frames; no production rendering change is authorized.
- Production/gameplay/render/audio/pause/controls/save source and build definitions preserved. Wave-ROM default remains non-exact; the legacy `PSVO` architecture checker still fails for a documented host-pause pre-copy ownership conflict. Full scope, remaining parity gates, licenses and observed build/test status: `R233_ACCELERATED_ROM_TO_PC_FULL_SWEEP.md`, `R233_VERIFICATION.md`.
- User prefers eliminating the actual gap, not endless isolated research checkpoints: next work should integrate original CPU/GPU/Blitter/OP *timing and visible frames* end-to-end, paired with authentic Jaguar reference, while retaining the stable port and never introducing guessed effects.

## R234 — Full 192×144/320×144 original CROSS GPU ↔ shipped compiled host color-parity sweep (2026-10-27)

**Breakthrough:** a new SHA-authenticated original-ROM tool `tools/audit_retail_cross_host_rgb16_parity_r234.py` compiles the *unchanged* shipped C `avp_gpu_rgb16_cross` helper into a temporary shared library and compares it directly against the original RISC kernels extracted from cartridge RDB.DTA. It tests all 17 kernel indices with randomized packed RGB16 pixel pairs and executes 16 original runtime stages across every synthetic 32-bit pixel pair in full 192×144 and 320×144 images: **589,824 word comparisons**, with original-vs-host per-stage checksums. RGB16 arithmetic **matches exactly** at runtime stages 1–6, 8–9, 16, but mismatches at stages **7 and 10–15**; stage 12 differs on every pair in both full synthetic scenes. This identifies a definite gap in the generality of the PC's host crossfade helper (16-bit per-pixel fractions vs original 32-bit packed-word staged operations); not an assumed hardware timing difference.

New independent exact CPU reference `tools/retail_cross_rgb16_reference_r234.c` encodes the *source-verified* RISC operation bases/shifts/masks for all 17 dispatch indices and **matches original GPU instruction execution for every test**. It is confined to `tools/` and is not part of production. Full methodology and output: `R234_CROSS_RGB16_ROM_VS_HOST_FULL_FRAME_PARITY.md` and `.log`. **Do not globally patch the working renderer** without original mode/caller, source image buffer, pixel-pair alignment and Object Processor displayed-phase provenance: the helper has multiple callers, and this audit only proves arithmetic mismatch, not a live game 1:1 visual fix. Preserve all working functionality and all previous research. No original game art, ROM, or DSP programs bundled. Strict build/test results and known `PSVO` architecture failure in `R234_VERIFICATION.md`.

## R235 — Original Intro CROSS direction/caller and live PC renderer integration sweep (2026-10-27)

- Read-only SHA-authenticated original ROM checks now connect intro modes and bounds to **seven exact original page calls** `$1D90E/$1D93A/$1D95C/$1D97E/$1D9A0/$1D9C2/$1D9EE`, beginning from explicit direction −1 and reversing after each synchronous original GPU-completed CROSS. Verified original direction/bound writes `$4BED4/$4BED8/$4BEDC`, `$1DF2C` geometry and `$1E152` negate yield original 8-step CPU object X positions varying by original page (58, 18→46, 114→86). The host currently paints the 192×144 scene always at X=18. In **53/56** original page object updates, CPU OP X differs from that host coordinate; this is a placement data-path gap, not a proven count of mismatched displayed hardware frames.
- New offline C test links the **actual production** frontend renderer without modifying it and passes real `MJPP`, eight `TICK`, `MJPS` events on synthetic 192×144 art. Across those ticks it observes fixed host nonblack picture X=18…209 and host color phases 2,4,6,8,10,12,14,16; comparisons with R234 verified original packed GPU arithmetic differ at the **three tested live phases 10,12,14**, and agree at 2,4,6,8,16 for the chosen pair. This establishes that the actual scene call consumes the non-exact helper, not merely a standalone hypothetical C function.
- New audit `tools/audit_retail_cross_intro_live_host_r235.py` and executable-offline-only harness `tools/retail_cross_live_host_probe_r235.c`; complete findings at `R235_INTRO_CROSS_CPU_GPU_HOST_INTEGRATED_SWEEP.md`. All previous proof and working production src/include/tests/build code preserved. The original CPU/GPU/Blitter/TOM *displayed-frame* chronology still requires real hardware or faithful coupled execution before narrow production patch; no substitute animation or arbitrary fade timing introduced. Original credits, licenses, cumulative addenda, native dual-compiler release and no commercial ROM/assets retained.

## R236 — Coupled CROSS CPU pre-GPU / GPU-publication chronology (2026-10-27)

- SHA-verified original 68000 control flow at `$1DF2C..$1DFE4` proves **eight original `One_Tick` / `Make_New` object-position updates finish BEFORE the GPU job is launched** at `$1E02E/$1E038`. This is not the host's current eight-frame RGB16 blend. Only after the CPU's eight-tick loop does the original GPU perform 16 144-row RGB16 stages, while CPU `$1E094..$1E14E` rebuilds OP picture records from `$7FA4` and polls GPU completion `$7F80=2`; `$7FA8` is the original VBlank/list acknowledgment. Original 16 stages are *not* established as 16 visible screen frames.
- New `tools/audit_retail_cross_two_epoch_handoff_r236.py` authenticates 49 68000 opcode groups, 45 GPU instruction checkpoints, six 68000 branch destinations, all seven original intro page directions, both eight-tick and 16-stage CPU OP-X sequences, and the unmodified PC MJPP → eight TICK → MJPS ordering. The current PC frontend draws phases 2..16 during the *pre-GPU* ticks and ends cross presentation when the real GPU work would only be starting. This is an original instruction/order mismatch, not a guessed fade duration.
- Previous original-GPU color math (R234) and intro CPU X positions (R235) now have a more precise integration target: **two original presentation epochs**; the remaining block is verified live buffer identity, 68000/GPU/Blitter interleaving and TOM scanout. No speculative production rendering/audio/gameplay edits, no diagnostic patches, no user ROM/media redistribution. Preserve all prior gameplay, HUD, pause, audio, controls, saves, licensing, four-job builds and complete-source native dual-compiler packaging. Refer to `R236_CROSS_TWO_EPOCH_DISPLAY_HANDOFF_SWEEP.md` and `R236_VERIFICATION.md`.

## R237 — Source-backed CROSS GPU result-buffer ping-pong and publication (2026-10-27)

- Verified original GPU phase-end instructions directly across all 16 runtime stages: original result buffers A=`$7F84` and B=`$7F88` alternate as GPU destinations; `$7FA4` publishes B after odd stages, A after even stages; the **first stage performs an extra intermediate `$7FA4=A` store** before publication B. CPU read of `$7FA4` builds its OP bitmap phrase; original GPU progress `$7FB4` is posted **before** 144 row updates; stage16 `$7FA8` acknowledgment precedes status `$7F80=2`.
- The new ROM-only `tools/audit_retail_cross_buffer_pingpong_r237.py` interprets verified original GPU stage-tail code with real branch-delay slots in 4 mode scenarios, 64 stage instances, and the existing independently recovered R218 pre-kernel register state. External VBlank ACK injection and pointer values are **clearly synthetic**; no final displayed frame is invented.
- Together with R234–R236 this yields the original logical two-epoch transition, exact packed RGB16 arithmetic, page-specific original Object Processor positions and the buffer ping-pong schema. Remaining gap: synchronized CPU/GPU/Blitter/TOM scanout and actual video publication; do not patch production presentation using guessed stage/frame correspondences. Preserve all 267 production/build files, licenses, current playable features, no diagnostic patches. See `R237_ORIGINAL_CROSS_GPU_BUFFER_PUBLICATION_SWEEP.md` and `R237_VERIFICATION.md`.

## R238 — Original CPU busy-poll and asynchronous GPU/VBlank/OP record handoff (2026-10-27)

- New SHA-authenticated retail ROM audit `tools/audit_retail_cross_cpu_busy_poll_r238.py` checks six *complete* retail 68000 instruction windows (CPU post-launch polling loop, original `Make_New` packed-record builder, VBlank ISR, and all three 6/8/10-record callback copy/ACK handlers) plus 45 GPU instruction checkpoints. The CPU loop `$1E094..$1E150` reads `$7FB4`, copies current `$7FA4` into picture data, calls `Make_New`, and checks `$7F80==2`; BNE directly repeats. **There is no One_Tick/STOP/VBlank wait in this second-epoch CPU loop or in Make_New.** VBlank list copies/ACKs are separately interrupt driven, while the GPU is gated by `$7FA8`. Therefore a progress-stage value is not a completed or displayed-frame ID.
- Original stage-1 `$7FA4` pointer is **mode dependent** before stage-end (old source C in mode 1; A in 2/4/7); the GPU publishes A transiently and then completed B. Stages 2..16 alternate previous/new A/B pointers depending on whether CPU reads before or after actual GPU publication. These are *possible CPU instruction interleavings*, not an observed TOM scanout or guaranteed race.
- All production and build definitions preserved unchanged; no diagnostic patches or guessed visual effects. Hardware-level synchronized 68000/GPU/Blitter/VBlank/OP trace or validated image captures remain mandatory before the exact correction. See `R238_CROSS_CPU_GPU_VBLANK_POLLING_SWEEP.md` and `R238_VERIFICATION.md`. Preserve original credits, licenses, cumulative addendum and current GCC/Clang release policy.


## R239 — Original CROSS CPU pending object ↔ VBlank list shared-record footprint (2026-10-27)

- Source-verified original 68000 `$1E0F0` sets pending object pointer `$4BEE8=$4FC40`; four `Make_New` `MOVE.L D0,(A0)+` instructions then fill `$4FC40/$4FC44/$4FC48/$4FC4C` in sequence. Original 6-/8-/10-record callbacks separately copy that same third record from `$4FC40..$4FC4C` into `$50C40..$50C4C`. The six-record path conditionally *also* patches its first source word at `$4FC40` from current GPU `$7FA4` before copying and adds 2 to each copied first longword for the list link. All three callbacks ACK `$7FA8` only after their copy path. These facts connect live busy-poll `Make_New` source changes to VBlank list publication and do not prove an atomic display-frame commit.
- Crucial 68000 scheduling constraint: its own VBlank ISR suspends the same CPU and returns with `RTE`; it cannot arbitrarily interleave individual callback instructions with `Make_New` instructions. New ROM-authenticated `tools/audit_retail_cross_object_record_interleaving_r239.py` verifies six full original 68000 executable windows, 32 targeted opcode groups, and only **five candidate ISR-entry cuts** around the four CPU record stores. Synthetic incomplete-source-record snapshots are possible if an interrupt is accepted mid-construction; **no real runtime mixed record, visible tearing or TOM pixel pattern is claimed**. Six-record patch is conditional on the original guards; other callbacks use different patches.
- The original GPU/Blitter/OP stage-to-visible-frame schedule is still unresolved. Do not introduce speculative timings, manufactured intermediate frames, global color math patches, diagnostic builds, or working gameplay/audio/controls/HUD/pause/save edits. Preserve the native Linux GCC+Clang complete-source releases, full historic addendum, original credits and licenses, and exclude commercial ROM/art. See `R239_CROSS_CPU_IRQ_SHARED_RECORD_FOOTPRINT_SWEEP.md` and `R239_VERIFICATION.md`.


## R240 — Original CROSS GPU ACK-clear timing windows and TOM publication boundary (2026-10-27)

- Original GPU stage tail `$F03484/$F03490` publishes the stage-1 transient and final pointer, then `$F034A0` **clears** shared `$7FA8`, and `$F034A2..$F034A6` polls for a later nonzero acknowledgment. The 68000's three list-copy callbacks write `$7FA8=1` after their copy body. An ACK supplied between publication and the GPU clear is overwritten; it does not release the stage. Original VBlank ISR writes TOM INT1 and INT2 then returns with RTE, a real bus-priority handoff.
- New canonical-ROM offline `tools/audit_retail_cross_irq_ack_windows_r240.py` verifies six full original 68000 windows, ten targeted ISR/callback instructions, 45 GPU checkpoints, and executes real GPU stage-tail instructions with branch delay slots across 4 GPU modes × 16 stages × 3 explicitly **synthetic** callback timing windows = **192 tail executions**. The early/late ACK schedule variants produce different acknowledgment/read counts without altering the published picture-buffer ping-pong order. These are legal illustrative event orderings, NOT historical timings or displayed frames.
- Jaguar TOM processes an object list/line buffer per scanline, so a completed CPU list copy and a GPU ACK cannot be equated to an atomic displayed frame. Interrupt acceptance, actual bus arbitration, callback guards, and exact TOM scanline sampling remain unverified; do not replace the working host CROSS effect with guessed durations, fake frames, or unproven atomic commits. Preserve all existing production features, 267 unchanged production/build files, original licensing and credits, dual native Linux compilers, complete source history, and exclude the retail ROM/assets. Detailed report `R240_CROSS_IRQ_ACK_WINDOW_AND_TOM_SCANOUT_SWEEP.md` and `R240_VERIFICATION.md`.

## R241 — Original VBlank callback guard outcomes; GPU ACK does not imply updated Object Processor list (2026-10-27)

- Original authenticated 68000 opcode and branch-target reconstruction resolves all six-/eight-/ten-record callback exit paths. The six-record callback at `$1E34A` branches directly to `$1E3BE` **ACK+RTS** when the source head `$4FC00` is zero; the ten-record callback at `$1E804` likewise branches directly to `$1E85E` **ACK+RTS** with an empty head. In both cases, **no staged list copy takes place although `$7FA8=1` is posted**. The eight-record callback does not have the same initial source-head guard.
- In the nonempty six-record path, `$4BE20=0` skips only the GPU pointer rewrite, not the list copy; `$4BE20≠0` uses current `$7FA4` to update the picture object's source first word at `$4FC40` before copying to `$50C40`. The original CROSS GPU-launch sequence first writes `$4BE20=1`, establishing patch-enabled intent while that flag and callback remain active.
- New independently ROM-verified `tools/audit_retail_cross_irq_guard_ack_r241.py`: **43 original opcode groups, 3 exact 68000 BEQ.W target checks, 12 synthetic guard cases, 4 ACK-without-copy cases**. The previous R239–R240 description of an ACK as necessarily occurring “after a list copy” is qualified: it occurs after the **copy path**, which might be skipped. ACK acceptance, copy success, CPU source construction, and TOM consumption are separate events.
- No verified original IRQ timing, real empty-head incidence, displayed frame sequence, or exact CROSS presentation correction yet. No working production renderer, audio, gameplay, input, pause, HUD or saves changed; no diagnostic or speculative patch. Cumulative addendum, GCC/Clang source releases, credits, licenses and original commercial ROM exclusion retained. See `R241_CROSS_VBLANK_CALLBACK_GUARD_ACK_FULL_SWEEP.md` and `R241_VERIFICATION.md`.


## R242 — Original frontend third PRE_LIST branch reaches dynamic staging RAM (2026-10-27)

- Authenticated retail instructions at `$1BE78..$1BE9E` explicitly initialize both source `$4FC00` and staging `$50C00` list heads with STOP `(0,4)`. `$1BEA0..$1BEB6` set A1=`$50C00`, A0=`$7560`, YPOS=0 and CC=2, then invoke the exact retail `$927A` BRANCHOBJ phrase writer. The resultant bytes are verified by instruction-derived arithmetic: `$000000A1 $80008003` = `LINK $50C00`, `CC2`, `YPOS0`, `TYPE3`.
- The static TOM OLP `$7548` reaches `$50C00` for all 240 NTSC and 280 PAL active VC line positions through original branches `$7548 → $7550 → $7560`. The same branch graph terminates at `$7558 STOP` outside video bounds. This closes the logical gap between prior PRE_LIST construction (R224) and the VBlank list writers (R222/R241); no per-frame OLP repoint is necessary.
- New `tools/audit_retail_cross_op_dynamic_chain_r242.py` validates the complete original instruction groups and both PAL/NTSC active-line routes. Unresolved: actual TOM memory-fetch timestamps and bus arbitration relative to ISR/GPU writes, OP header self-modification, final visible CROSS frame sequence. No speculative production code changes, diagnostic patches, or commercialization of original resources; preserve all working behaviors, current dual GCC/Clang releases, licensing, and cumulative history. See `R242_CROSS_PRELIST_THIRD_BRANCH_STAGED_LIST_FULL_SWEEP.md` and `R242_VERIFICATION.md`.

- **Additional VI timing constraint:** Retail `$9192` BSR and `$91A2..$91B4` explicitly program TOM VI to `(saved VDE/2)*2+3=VDE+3` half-line units: NTSC `$01FF` after `$01FC`; PAL `$025F` after `$025C`; values satisfy Atari odd-VI non-interlaced requirement. This places programmed VBlank IRQ **after** active processing, but callback duration/bus priorities and TOM fetch timestamps remain unmeasured.


## R243 — Original CROSS VBlank ISR bus priority restore and in-place OP list publication (2026-10-27)

- Canonical retail 68000 VBlank ISR performs callback JSR **before** `INT1=$0101` ($F000E0) and `INT2` write ($F000E2), then RTE. Documented `INT2` register restores GPU/Blitter priorities reduced during CPU interrupt servicing. Consequently the GPU ACK `$7FA8` written inside a callback, interrupt acknowledgment, GPU arbitration resume, CPU RTE, and TOM scanout are **distinct events**. The ISA/hardware constraints do not prove actual bus cycles.
- Original source-to-staged list publication happens **in place** at the TOM-active `$50C00` records, not through a final atomic OLP swap. ROM-verified sequential longword copy paths write 24 (6-record), 54 (8-record+tail) and 60 (10-record) words; 138 controlled synthetic memory states distinguish intermediate list versions. Empty-head guard on six/ten routes skips copy but still GPU-ACKs. The original programmed `VI=VDE+3` occurs after active video, but next-frame fetch versus callback completion is unverified; **no visible tearing or timing frequency is asserted**.
- New `tools/audit_retail_cross_irq_inplace_list_r243.py` verifies 71 unique exact retail instruction groups and controlled destination states. `R243_CROSS_ISR_BUS_RESUME_INPLACE_OP_PUBLICATION_FULL_SWEEP.md` contains proof, limitations and next gates. No production code, build definition, existing tests, assets or working behaviors were modified; no diagnostic patches. Original ROM excluded; full GCC+Clang Linux source release and credits/licenses retained.


## R244 — Original TOM VDE `$FFFF` vs software bottom + 3: corrected video-interrupt interpretation (2026-10-27)

- **Corrects an imprecision in R242/R243:** the saved software active bottom `$2EE98` (NTSC `$01FC`, PAL `$025C`) is distinct from the **actual TOM VDE `$F00048`**, which original `SetScreen` `$910E` programs to `$FFFF`. The hardware-documentation workaround prevents incorrect Object Processor active-display cutoff; picture boundaries instead come from the original `PRE_LIST` branch-object routing. Earlier uses of “VI=VDE+3” mean **software picture bottom + 3**, not TOM register VDE + 3.
- Original `$91A2..$91AE` uses half-bottom `$2EE96` to compute VI = `$01FF` NTSC / `$025F` PAL. Both authenticated call sites `$915C` and `$9192` are checked. New `tools/audit_retail_tom_real_vde_vs_soft_boundary_r244.py` verifies 86 unique original 68000 instruction groups, original phrase packing, both video modes, 240/280 active logical VC inputs and theoretical STOP routes; all R244 retail-ROM audit checks pass.
- The original Jaguar platform source already assigns `$FFFF` to VDE; no production renderer/driver patch was needed. This is a **retail-ROM evidence correction**, not cycle-accurate TOM fetch timing, measured callback completion or 1:1 CROSS visual parity. Preserve the working port and all historic source references; the original ROM stays user-owned and excluded. Details in `R244_HARDWARE_VDE_SOFTWARE_BOUNDARY_FULL_SWEEP.md` and `R244_VERIFICATION.md`.

## R245 — Coupled CROSS original-instruction partial-order sweep and unavailable video-period provenance (2026-10-27)

- The new read-only authenticated `tools/audit_retail_cross_integrated_order_r245.py` checks original 68000/GPU code with R239/R240/R241/R243/R244 and executes **192 original GPU stage-tail runs** with symbolic VBlank arrival windows, plus **1,920 combined CPU/IRQ callback cases** (five genuine instruction-boundary cuts × two original source-head guard outcomes). The 960 original-code-consistent source-list copies contrast with 960 acknowledgments that have no list copy; early GPU ACK clear calls for 64 extra acknowledgments in the controlled scenarios. These are **synthetic execution schedules**, not measured Jaguar frames. Identical GPU stage and ACK can correspond to five distinct pending/staged list records.
- The recovered **99,072-byte original 68000 image** contains zero literal occurrences of TOM absolute register addresses VP `$F0003E`, VBB `$F00040`, VBE `$F00042`, or VS `$F00044`, while original SetScreen explicitly programs VDB `$F00046`, VDE `$F00048=$FFFF`, and software-bottom-derived VI `$F0004E`. This is NOT a claim that firmware, indirect 68000 addressing, or other processors never change timing registers. Consequently no reliable field/blanking duration or exact TOM list-fetch timeline is derivable from this original code image alone. Video hardware can only be resolved with verified boot/runtime state and coupled timing evidence.
- Existing exact RGB16 GPU math and 16-stage publication chain remain validated. A production correction still requires the actual displayed-buffer timeline; do not invent one from symbolic possibilities. No production game logic, rendering, audio, input, HUD, pause, saves, build definitions, commercial ROM/art or licenses changed. Detailed proof and limitations: `R245_CROSS_INTEGRATED_PARTIAL_ORDER_AND_TIMING_GAP_FULL_SWEEP.md`; test results `R245_VERIFICATION.md`. Preserve working behavior and both strict native Linux builds.
