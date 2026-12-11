# R712 OpenGL draw-state and reticle clipping

Configure fixed texture parameters once per generated texture object. Texture eviction and context recreation reinitialize state. Bound the reticle pass to its exact +/-5-unit rectangle, clipped to the viewport; omit fully offscreen draws. No changes to shader color, projection or game rules. Independently authored using public OpenGL APIs; existing licensing unchanged.

27 reticle scenarios per fixture (three runs per compiler): 5,080 clipped pixels vs 860,517 viewport pixels, exact readback. 12 repeated cached submissions per fixture: zero texture parameter writes. Both incremental Release builds and 22 focused regression tests passed. Alien campaign retail logs show 421 GCC and 422 Clang verified frames, zero rejects, normal shutdown; outer collection timed out, exit codes not captured. Mesa llvmpipe, no physical GPU FPS claim. CPU reference rendering and independent sprite work remain outstanding.
