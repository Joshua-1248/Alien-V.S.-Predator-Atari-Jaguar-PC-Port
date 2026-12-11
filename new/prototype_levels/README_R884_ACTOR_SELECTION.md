# R884 — Prototype actor selection

F12 > Miscellaneous > Prototype Actor Set (Next Session)

- Match Level (default): selects the level's native prototype actor profile where recovered.
- Retail: use retail enemy definitions in prototype levels, without changing level data, placements, texture bank, transport or access rules.
- April 1994 (Partial): use the separate April living-enemy compatibility templates wherever supported in prototype levels.

The selected preference is persisted in settings.cfg as misc.prototype_actor_set=0, 1 or 2. It is latched by the shared InitAMPs campaign initialization, not by level changes or individual player swaps. For a running prototype campaign, return to retail and select the prototype again, or start a new multiplayer session. Retail levels always use retail actor templates regardless of the preference. The existing prototype level placement lists stay in force; the option does not invent enemies in empty 1993 maps.

The April bank has verified health/old-health values and the known attack-family mapping; its other fields still use compatibility values. The August Alpha and October Beta actor banks, prototype-specific AI, sprites and sounds remain unrecovered. No unsupported version is advertised as a selectable finished actor set. Match Level in early prototypes retains the previous compatibility behavior. No separate engine or game loop is introduced. All source edits are under new/.

Verification: GCC and Clang Release builds; 72 profile cases each across all four collections, including immutable retail behavior, session-latched preferences and invalid setting fallback; 920 April placement regressions and 686 living-enemy health checks per compiler; original projection verification and byte comparison of 2,481 source files outside new/. Live menu input, multiplayer gameplay, Windows builds and physical GPU verification not run in this revision.
