#ifndef AVP_PC_HYBRID_POSTFX_R779_H
#define AVP_PC_HYBRID_POSTFX_R779_H
#include <stdint.h>
#include "pc_scanlines.h"
#include "pc_hybrid_reticle.h"
/* All positions are local output pixels; no Jaguar or simulation state. */
typedef struct AvpHybridPostFx {
    uint32_t vignette_strength;
    int32_t crosshair_x,crosshair_y;
    uint32_t crosshair_unit;
} AvpHybridPostFx;
static inline int avp_hybrid_postfx_valid(const AvpHybridPostFx *fx,unsigned w,unsigned h)
{
    return fx && w && h && w<=8192u && h<=8192u && fx->vignette_strength<=100u &&
        fx->crosshair_unit<=3u && (!fx->crosshair_unit ||
        (fx->crosshair_x>=0 && fx->crosshair_y>=0 &&
        (unsigned)fx->crosshair_x<w && (unsigned)fx->crosshair_y<h));
}
/* Independent expected integer pixel operations for real swapchain proof.
 * Bounded dimensions prevent overflow in the matching 32-bit GLSL. */
static inline unsigned avp_hybrid_vignette_brightness(unsigned x,unsigned y,
    unsigned w,unsigned h,unsigned strength)
{
    if(!strength)return 256u;
    int dx=2*(int)x+1-(int)w,dy=2*(int)y+1-(int)h;
    unsigned a=(unsigned)(dx<0?-dx:dx)*1024u/w;
    unsigned b=(unsigned)(dy<0?-dy:dy)*1024u/h;
    unsigned r=a*a+b*b;
    unsigned t=r>=2100000u?255u:r<=400000u?0u:(r-400000u)*255u/1700000u;
    unsigned weight=(t*t*(765u-2u*t)+32512u)/65025u;
    return 256u-(weight*strength+50u)/100u;
}
static inline uint32_t avp_hybrid_postfx_rgb(uint32_t rgb,unsigned x,unsigned y,
    unsigned w,unsigned h,const AvpHybridPostFx *fx,const AvpPcScanlines *scan)
{
    if(fx){
        uint32_t reticle;
        if(fx->crosshair_unit && avp_pc_hybrid_reticle_pixel((int)fx->crosshair_unit,
            (int)x-fx->crosshair_x,(int)y-fx->crosshair_y,&reticle))rgb=reticle;
        rgb=avp_scanline_darken(rgb,avp_hybrid_vignette_brightness(x,y,w,h,fx->vignette_strength));
    }
    if(avp_scanline_active(scan))rgb=avp_scanline_darken(rgb,avp_scanline_weight(scan,x,y));
    return rgb;
}
#endif
