#ifndef AVP_STATIC_WORLD_SAVE_R622_H
#define AVP_STATIC_WORLD_SAVE_R622_H
#include "static_world_reuse_r527.h"
#if defined(__linux__)
int avp_static_world_save_parallel_r622(AvpStaticWorldReuse *c,
    const uint32_t *pixels,size_t count,const uint16_t *words,const unsigned char *valid);
#endif
#endif
