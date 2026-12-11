# RE #57 R647 — Earlier prolonged acid rescue and destination diagnostics

Baseline: R646 (R643 unavailable). Only production change: in `new/multiplayer/local_mp_bot.c`, reduce the prolonged wet-contact rescue threshold from 96 to 48 consecutive observed ticks. Existing geometry, acid immunity, native interactions, native MovePlayer/SafePos and damage behavior remain unchanged. No source edits outside new/multiplayer.

Exploratory trials in AUDIT/R647: extending the R646 dry supply approach produced no change; shorter final probe lost two arrivals. Both discarded. Threshold 64 improved contact totals but not arrivals, 32 worsened aggregate contact and lost a seed-1 arrival relative to 48. Selected 48 based on the tested deterministic native movement scenarios, not a universal optimum. 48 is not health-sensitive and fixture does not apply health damage.

| Dense 168-actor combined fixture | R646 | R647 |
|---|---:|---:|
| First dry observed |168|168|
| Final wet actors |1|0|
| Arrivals |143|144|
| Cumulative puddle-contact counts |7600|7343|
| Latest first dry tick |100|53|
| Sampled overlaps |0|0|
| Unarrived actors with arrived peer in target cell |20|19|

64-actor seed 0: 54 arrivals, 3224 contacts, last dry 53. Seed 1: 50 arrivals, 2982 contacts, last dry 52. Smaller fixtures unchanged. Of 24 non-arrivals, 19 share a destination cell with an arrived actor, 10 are within 2.5 tiles of exact goal (overlapping categories). Shared cell does not prove a goal is unreachable. All actors dry at final sample does not prove no interim re-entry. New regression enforces zero final wet, latest dry <=54, per-seed exposure limits and arrival floors. Baseline diagnostic uses the same output instrumentation but disables new limits; strengthened test fails on R646 at the maxdry assertion (before final-wet assertion was added).

Strict GCC/Clang Release incremental builds succeeded. Nine focused CTest cases plus standalone bot test per compiler passed; separately reran dense stress on both and matched output byte-for-byte. Protected-source check: 70 original files identical to reference, 41 compatibility delta replays, 180 forwarding files. Full suite, retail gameplay, health damage, Windows and distinct-goal doorway tests remain unverified. No ROM included. Next: test distinct destination positions and actual pickup ownership/retargeting, and route out of dry pockets without repeat acid exposure.
