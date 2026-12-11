#ifndef AVP_STATIC_WORLD_RESTORE_R617_H
#define AVP_STATIC_WORLD_RESTORE_R617_H
#include "static_world_reuse_r527.h"
#if defined(__linux__)
/* RGB-only cached world restoration. Native provenance, cache admission,
 * invalidation and depth ownership remain on the existing path. */
int avp_static_world_restore_parallel_r617(AvpStaticWorldReuse *c,
    uint32_t *pixels,size_t count,uint16_t *words,unsigned char *valid);
#endif
#endif
