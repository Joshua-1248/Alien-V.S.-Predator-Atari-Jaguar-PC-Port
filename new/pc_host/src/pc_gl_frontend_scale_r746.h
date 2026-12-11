#ifndef AVP_GL_FRONTEND_SCALE_R746_H
#define AVP_GL_FRONTEND_SCALE_R746_H
#include "../../game_micro_optimization/fullscreen_scale_r613.h"
/* The original frontend is 320x240, beginning at row 14. The caller
 * already computed the native aspect rectangle. The kernel clears margins
 * and writes each active row once, replicating repeated rows exactly. */
static inline int avp_gl_frontend_scale_r746(const uint32_t *src,
    unsigned sw,unsigned sh,uint32_t *dst,unsigned dw,unsigned dh,
    unsigned x,unsigned y,unsigned w,unsigned h)
{
    AvpFullscreenScaleR613 p;
    if(!src||sw<320u||sh<254u||sw>SIZE_MAX/sizeof(*src)/sh)return 0;
    if(!avp_fullscreen_scale_init_r613(&p,src+(size_t)14u*sw,
        320u,240u,sw,dst,dw,dh,x,y,w,h))return 0;
    avp_fullscreen_scale_rows_r613(&p,0u,dh);
    return 1;
}
#endif
