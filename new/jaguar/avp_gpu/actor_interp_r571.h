#ifndef AVP_ACTOR_INTERP_R571_H
#define AVP_ACTOR_INTERP_R571_H
#include "jaguar/avp_gpu/presentation_interp.h"
#include <stdint.h>
#include <math.h>

/* Host-only actor interpolation. Identical to the two scalar calls for
 * finite presentation alpha and representable results. Slot generation and
 * angular interpolation are intentionally handled by the caller. */
static inline s32 avp_r571_actor_axis(s32 previous,s32 current,double alpha)
{
    const int32_t delta=(int32_t)((u32)current-(u32)previous);
    if(delta==0 || delta>131072 || delta< -131072)return current;
    return (s32)((double)previous+(double)delta*alpha);
}
static inline void avp_r571_actor_xy(s32 px,s32 py,s32 *x,s32 *y,double alpha,int micro)
{
    if(!micro || !isfinite(alpha)){
        *x=avp_presentation_interpolate_fixed(px,*x,alpha,2L<<16);
        *y=avp_presentation_interpolate_fixed(py,*y,alpha,2L<<16);
        return;
    }
    if(px==*x && py==*y)return;
    if(alpha<0.0)alpha=0.0;
    if(alpha>1.0)alpha=1.0;
    *x=avp_r571_actor_axis(px,*x,alpha);
    *y=avp_r571_actor_axis(py,*y,alpha);
}
#endif
