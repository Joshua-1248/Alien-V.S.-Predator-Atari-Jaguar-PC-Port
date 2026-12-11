#ifndef AVP_WALL_FILTER_UV_R786_H
#define AVP_WALL_FILTER_UV_R786_H
#include <math.h>
#include "hires_wall_sample.h"
/* Same coordinates as the original host filtered wall sampler. The source
 * column is already remapped for reflection, sliding doors and hi-res art. */
static inline double avp_wall_filter_u_r786(double tc,int source_tx,unsigned width,int reflected){
    double fu=tc*(double)width;
    double rem=fu-floor(fu);
    if(reflected)rem=1.0-rem;
    double u=((double)source_tx+rem)/(double)width;
    return u<0.0?0.0:u>1.0?1.0:u;
}
static inline double avp_wall_filter_u_r891(double tc,int raw_tx,int source_tx,unsigned width,int reflected,unsigned type){
    if(width>128u||(width==128u&&type==13u))return avp_gpu_hires_wall_u(raw_tx,tc,reflected,type==13u);
    return avp_wall_filter_u_r786(tc,source_tx,width,reflected);
}
static inline double avp_wall_filter_v_r786(int y,int base,int height,int shift){
    double v=((double)(y-base)+0.5)/(double)height+(double)shift/128.0;
    return v<0.0?0.0:v>1.0?1.0:v;
}
#endif
