#ifndef AVP_NATIVE_CRY_FLOOR_SPAN_R562_H
#define AVP_NATIVE_CRY_FLOOR_SPAN_R562_H
#include <math.h>
#include "native_cry_live_r557.h"
#include "jaguar/avp_gpu/host_flat_shading.h"
#include "jaguar/avp_gpu/floor_cell_sampling.h"
/* Row workers own disjoint validity bytes; unaligned rows run serially. */
static inline void avp_r562_valid_span(AvpNativeCrySurface *s,size_t i,size_t end,int valid){
    while(i<end && (i&7u))avp_native_cry_set_valid(s,i++,valid);
    size_t bytes=(end-i)/8u;
    if(bytes){memset(s->valid+i/8u,valid?255:0,bytes);i+=bytes*8u;}
    while(i<end)avp_native_cry_set_valid(s,i++,valid);
}
/* Point-sampled rows only. Preserve repeated binary64 additions, exact cell
 * edge tests and untouched holes. No geometry or shading changes. */
static inline void avp_r562_native_floor_span(AvpNativeCrySurface *s,size_t first,unsigned width,
    const u8 *maze,unsigned mw,unsigned mh,unsigned ceiling,
    double wx,double wy,double dx,double dy,const AvpGpuRgbImage *const textures[256],
    const unsigned rotations[256],const u8 shades[256],const u32 lut[65536]){
    unsigned x=0;
    /* R574: finite repeated additions cannot reverse direction. Leave
     * the invalid suffix untouched, including RGB, CRY and validity. */
    const int skip_outside=isfinite(dx) && isfinite(dy);
    while(x<width){
        int cx,cy;
        if(!avp_gpu_floor_valid_cell(wx,wy,mw,mh,&cx,&cy)){
            if(skip_outside && ((wx<0.0 && dx<=0.0) ||
               (wx>=(double)mw && dx>=0.0) ||
               (wy<0.0 && dy<=0.0) ||
               (wy>=(double)mh && dy>=0.0)))break;
            ++x;wx+=dx;wy+=dy;continue;
        }
        const unsigned id=maze[((size_t)cy*mw+(unsigned)cx)*8u+(ceiling?4u:5u)];
        const AvpGpuRgbImage *t=textures[id];
        const double minx=cx,miny=cy,maxx=minx+1.0,maxy=miny+1.0;
        const unsigned start=x;
#define R562_ADVANCE() do {++x;wx+=dx;wy+=dy;} while(0)
#define R562_IN_CELL() (x<width && wx>=minx && wx<maxx && wy>=miny && wy<maxy)
        if(!t){do {R562_ADVANCE();} while(R562_IN_CELL());continue;}
        const int tw=t->width,th=t->height;
        const unsigned rot=tw==th?rotations[id]:0u;
        const int native=t->cry16 && !t->alpha && tw>0 && th>0;
        if(tw<=0||th<=0){do{s->rgb[first+x]=0x005a462du;R562_ADVANCE();}while(R562_IN_CELL());}
        else if(native && rot==0u && tw==128 && th==128 && mw<=16777215u && mh<=16777215u){
            do {
                const unsigned idx=(((unsigned)(int)(wy*128.0)&127u)<<7)|((unsigned)(int)(wx*128.0)&127u);
                const u16 word=t->cry16[idx];const u16 shaded=(u16)((word&0xff00u)|shades[word&255u]);
                s->words[first+x]=shaded;s->rgb[first+x]=lut[shaded];R562_ADVANCE();
            }while(R562_IN_CELL());
        }else{
            do {
                int tx=(int)((wx-minx)*tw),ty=(int)((wy-miny)*th);
                const int ox=tx,oy=ty;
                switch(rot){case 1u:tx=oy;ty=th-1-ox;break;case 2u:tx=tw-1-ox;ty=th-1-oy;break;case 3u:tx=tw-1-oy;ty=ox;break;default:break;}
                if(native){const u16 word=t->cry16[(size_t)ty*(unsigned)tw+(unsigned)tx];
                    const u16 shaded=(u16)((word&0xff00u)|shades[word&255u]);s->words[first+x]=shaded;s->rgb[first+x]=lut[shaded];}
                else s->rgb[first+x]=avp_gpu_host_flat_sample_inbounds(t,(unsigned)tx,(unsigned)ty,shades,lut);
                R562_ADVANCE();
            }while(R562_IN_CELL());
        }
        avp_r562_valid_span(s,first+start,first+x,native);
#undef R562_ADVANCE
#undef R562_IN_CELL
    }
}
#endif
