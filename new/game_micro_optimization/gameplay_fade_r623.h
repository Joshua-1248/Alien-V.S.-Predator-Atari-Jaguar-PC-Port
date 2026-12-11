#ifndef AVP_GAMEPLAY_FADE_R623_H
#define AVP_GAMEPLAY_FADE_R623_H
#include <stdint.h>
#include <stddef.h>
#if defined(__linux__)
/* Separate snapshot and destination; synchronous, no retained pointers.
 * Caller validates the matching geometry and enables the PC optimization. */
void avp_gameplay_fade_parallel_r623(const uint32_t *snapshot,uint32_t *dst,
    unsigned width,unsigned height,uint16_t mod,const uint8_t *q,size_t qsize,int black);
#endif
#endif
