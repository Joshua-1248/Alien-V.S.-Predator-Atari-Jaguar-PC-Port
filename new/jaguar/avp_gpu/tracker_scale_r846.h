#ifndef AVP_TRACKER_SCALE_R846_H
#define AVP_TRACKER_SCALE_R846_H
#include <stdint.h>
/* R847: faithful high-resolution tracker upscale.
 * Preserve the exact indexed source pixel in every 2x destination quadrant.
 * This avoids the R846 corner-reconstruction/posterization look and keeps
 * glyphs, weapon icons and tracker artwork crisp and Jaguar-faithful. */
static inline uint32_t avp_tracker_scale2x_r846(uint32_t b,uint32_t d,uint32_t e,uint32_t f,uint32_t h,unsigned right,unsigned bottom){
    (void)b;(void)d;(void)f;(void)h;(void)right;(void)bottom;
    return e;
}
#endif
