#ifndef AVP_FLOOR_RGB_AF_R632_H
#define AVP_FLOOR_RGB_AF_R632_H
#include "floor_rgb_r629.h"
/* Opaque RGB source/mip only, validated dimensions and bounded finite offsets.
 * Shade before interpolation, round each tap, then average the rounded taps. */
typedef struct AvpRgbFloorBlockR632 {
    const uint8_t *rgb;
    unsigned width,height,stride,power_of_two,taps;
    double u_offset[16],v_offset[16];
} AvpRgbFloorBlockR632;
int avp_filter_rgb_floor_prepare_r632(AvpRgbFloorBlockR632 *b,const AvpGpuRgbImage *s,
    const AvpFilterImage *mips,AvpFilterPlan plan);
static inline uint32_t avp_r632_rgb_tap(const AvpRgbFloorBlockR632 *b,const uint8_t lut[256],double u,double v)
{
    const unsigned w=b->width,h=b->height;
    const double fx=u*(double)w-0.5,fy=v*(double)h-0.5;
    int x=(int)fx,y=(int)fy; x-=fx<(double)x;y-=fy<(double)y;
    unsigned ax=(unsigned)((fx-(double)x)*1024.0+0.5),ay=(unsigned)((fy-(double)y)*1024.0+0.5);
    if(ax>1024u)ax=1024u;
    if(ay>1024u)ay=1024u;
    unsigned x0,y0;
    if(b->power_of_two){x0=(unsigned)x&(w-1u);y0=(unsigned)y&(h-1u);}
    else {if(x>=0&&(unsigned)x<w)x0=(unsigned)x;else{int k=x%(int)w;x0=(unsigned)(k<0?k+(int)w:k);}
          if(y>=0&&(unsigned)y<h)y0=(unsigned)y;else{int k=y%(int)h;y0=(unsigned)(k<0?k+(int)h:k);}}
    const unsigned x1=x0+1u==w?0u:x0+1u,y1=y0+1u==h?0u:y0+1u;
    const size_t row0=(size_t)y0*w,row1=(size_t)y1*w;
    const uint32_t c00=avp_r629_rgb_texel(b->rgb+b->stride*(row0+x0),lut),c10=avp_r629_rgb_texel(b->rgb+b->stride*(row0+x1),lut),c01=avp_r629_rgb_texel(b->rgb+b->stride*(row1+x0),lut),c11=avp_r629_rgb_texel(b->rgb+b->stride*(row1+x1),lut);
    const unsigned w00=(1024u-ax)*(1024u-ay),w10=ax*(1024u-ay),w01=(1024u-ax)*ay,w11=ax*ay;
    uint64_t rb=(UINT64_C(524288)<<32u)|UINT64_C(524288);
    unsigned g=524288u;
    g+=avp_r625_flat_rgb_pair(c00,w00,&rb);g+=avp_r625_flat_rgb_pair(c10,w10,&rb);
    g+=avp_r625_flat_rgb_pair(c01,w01,&rb);g+=avp_r625_flat_rgb_pair(c11,w11,&rb);
    return (uint32_t)((rb>>36u)&0xff0000u)|((g>>20u)<<8u)|(uint32_t)((rb>>20u)&255u);
}
static inline uint32_t avp_r632_rgb_floor(const AvpRgbFloorBlockR632 *b,const uint8_t lut[256],double u,double v)
{
    const unsigned taps=b->taps;
    if(taps<=1u)return avp_r632_rgb_tap(b,lut,u,v);
    unsigned r=0,g=0,bl=0;
    for(unsigned i=0;i<taps;i++){
        const uint32_t c=avp_r632_rgb_tap(b,lut,u+b->u_offset[i],v+b->v_offset[i]);
        r+=c>>16u;g+=(c>>8u)&255u;bl+=c&255u;
    }
    return (((r+taps/2u)/taps)<<16u)|(((g+taps/2u)/taps)<<8u)|((bl+taps/2u)/taps);
}
#endif
