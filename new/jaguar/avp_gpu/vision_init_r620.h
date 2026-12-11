#ifndef AVP_VISION_INIT_R620_H
#define AVP_VISION_INIT_R620_H
#include "vision_coverage_r537.h"
#include <limits.h>
#include <string.h>
/* Only the large RGB dual-mask path defers heat initialization to the
 * scenery tag job. No consumer of the heat plane runs before actor draws. */
static inline int avp_vision_init_eligible_r620(unsigned w,unsigned h,int micro,int native,
                                               const uint32_t *background,const uint32_t *heat)
{
#if defined(__linux__)
    return micro && !native && background && heat && w>=2560u && h>=1440u &&
        (uint64_t)w*h<=UINT_MAX && (uint64_t)w*h<=SIZE_MAX/sizeof(uint32_t);
#else
    (void)w;(void)h;(void)micro;(void)native;(void)background;(void)heat;
    return 0;
#endif
}
typedef struct AvpVisionInitR620 {
    uint32_t *scene,*heat;
    unsigned width;
} AvpVisionInitR620;
static inline void avp_vision_init_rows_r620(void *context,unsigned first,unsigned last)
{
    const AvpVisionInitR620 *p=context;
    const size_t off=(size_t)first*p->width,n=(size_t)(last-first)*p->width;
    /* Keep the exact R618 tag kernel and use libc's optimized zero fill.
     * Disjoint rows; no new shared state or secondary worker dispatch. */
    memset(p->heat+off,0,n*sizeof(*p->heat));
    avp_vision_coverage_begin(p->scene+off,n);
}
#if defined(__linux__)
void avp_vision_init_dispatch_r620(AvpVisionInitR620 *p,unsigned h);
#endif
#endif
