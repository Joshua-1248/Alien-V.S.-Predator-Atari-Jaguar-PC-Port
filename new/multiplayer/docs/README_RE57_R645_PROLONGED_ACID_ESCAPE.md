# RE #57 R645 — Prolonged acid-contact escape

Baseline: R644, itself based on user-provided R642 (R643 unavailable).

The R644 concentrated 64-bot, seed-1 failure was bot 27, continuously wet for 240 observations, with 504 summed puddle-contact ticks. Late trace showed repeated north/south reversals around x=32.512, y=32.776–32.814, usually with two contacts. Physical stall rarely registered because actual movement was occurring. Baseline trace, peer coordinates and six-case stress results are preserved in AUDIT/R645.

New recovery is limited to vulnerable bots with 96 consecutive wet tick intervals and more than three observed solids. Search 64 headings and candidate distances up to 1.2 tiles for a dry point with a damage-boundary margin, using existing wall, lane and swept peer geometry guards. Retain the selected point while its next segment is clear; replan when blocked. Reset on dry contact, observation discontinuity or interaction exclusion. This is a conservative PC bot policy, not original Jaguar AI; actual MovePlayer and collision/damage remain unchanged. No interaction or attack bits are cleared. Dense stress fixture now registered in CTest, with escape, arrival-floor and zero-overlap checks.

Both strict Release GCC and Clang incremental builds/link succeeded. Nine selected CTest fixtures plus standalone local multiplayer bot test passed under each compiler (20 fixture runs). Both compilers produced identical dense stress metrics: 168/168 escaped vs 167/168; 102/168 arrived (unchanged); 7600 contact ticks vs 7882; zero observed peer overlaps. Previously failing 64-bot seed-1 case: 64/64 escaped, 33/64 arrived, 3090 contacts vs 3372, last first-dry observation at tick 100. Other five scenarios unchanged. Native spawn and separated crowd fixtures also passed. Clang emitted existing-style .avp_game_state section-type warning on link.

Limits: this is a synthetic native MovePlayer fixture, not actual retail gameplay or health damage simulation. First dry does not imply permanent safety; arrival remains 102/168. 96-tick gate is deliberately conservative and does not establish survivability. No full regression suite, Windows build, or retail ROM session was executed. R645 does not claim to recover missing R643.

Both Linux binaries and full source included. Protected-source integrity check: 70 exact originals, 41 compatibility delta replays, 180 forwarding files. All production/test changes under new/multiplayer. Existing historical evidence retained.
