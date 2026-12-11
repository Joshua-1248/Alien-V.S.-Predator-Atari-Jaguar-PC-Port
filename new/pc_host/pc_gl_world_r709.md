# R709: OpenGL world shader uniform cache

The independently authored R704 OpenGL world adapter caches the 26 uniform
locations after linking its private GLSL program. The integer uniform values
are tracked individually, so identical values need not be sent again. The
cache is context-owned and reset on context recreation. Draw errors discard
value validity. The fallback presenter uses a separate program and cannot
mutate these uniforms. No changes to shader math, geometry, texture uploads,
CPU reference checks, or original Jaguar source. No external implementation
or library copied; system GL and existing licensing remain unchanged.

The R704 fixture now asserts that repeated submissions perform no name
lookups and skip more writes than they issue. It retains exact readback tests
for changed viewport/effects, context recreation, source mutation and
fallback. Counters measure driver API call reductions, not gameplay FPS.
