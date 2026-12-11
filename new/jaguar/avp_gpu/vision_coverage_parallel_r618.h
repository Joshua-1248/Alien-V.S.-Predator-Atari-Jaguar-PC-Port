#ifndef AVP_VISION_COVERAGE_PARALLEL_R618_H
#define AVP_VISION_COVERAGE_PARALLEL_R618_H
#include "vision_coverage_r537.h"
#include "hud_coverage_r541.h"
typedef enum AvpCoverageOpR618 { AVP_COV_TAG_R618, AVP_COV_RETAG_R618,
    AVP_COV_FINISH_R618, AVP_COV_HEAT_R618, AVP_COV_HUD_R618 } AvpCoverageOpR618;
typedef struct AvpCoveragePassR618 {
    uint32_t *scene,*background,*heat;
    unsigned width;
    AvpCoverageOpR618 op;
} AvpCoveragePassR618;
/* Production surfaces are disjoint; each worker owns whole rows. */
static inline void avp_coverage_rows_r618(void *context,unsigned first,unsigned last)
{
    const AvpCoveragePassR618 *p=context;
    const size_t off=(size_t)first*p->width,n=(size_t)(last-first)*p->width;
    uint32_t *s=p->scene?p->scene+off:NULL,*b=p->background?p->background+off:NULL,
        *h=p->heat?p->heat+off:NULL;
    switch(p->op){
    case AVP_COV_TAG_R618: avp_vision_coverage_begin(s,n);break;
    case AVP_COV_RETAG_R618: avp_vision_actor_finish_retag_r594(s,b,n);break;
    case AVP_COV_FINISH_R618: avp_vision_coverage_finish_r593(s,b,h,n,1);break;
    case AVP_COV_HEAT_R618: avp_vision_heat_refresh_r592(h,s,n);break;
    case AVP_COV_HUD_R618: avp_hud_coverage_resolve_r591(h,b,n);break;
    }
}
#if defined(__linux__)
void avp_coverage_dispatch_r618(AvpCoveragePassR618 *p,unsigned height,int enabled);
#endif
#endif
