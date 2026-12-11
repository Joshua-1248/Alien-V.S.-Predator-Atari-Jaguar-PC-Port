#ifndef AVP_FULLSCREEN_SCALE_R613_H
#define AVP_FULLSCREEN_SCALE_R613_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "../pc_host/include/pc_scale_integer_r749.h"
/* Independent buffers; workers own disjoint output rows and copy only their own previous row. */
typedef struct AvpFullscreenScaleR613 {
    const uint32_t *src; uint32_t *dst;
    unsigned sw,sh,stride,dw,dh,x,y,w,h,factor,samples[4096];
} AvpFullscreenScaleR613;
static inline int avp_fullscreen_scale_init_r613(AvpFullscreenScaleR613 *p,
    const uint32_t *src,unsigned sw,unsigned sh,unsigned stride,
    uint32_t *dst,unsigned dw,unsigned dh,unsigned x,unsigned y,unsigned w,unsigned h)
{
    if(!p||!src||!dst||!sw||!sh||stride<sw||!dw||!dh||!w||!h||w>4096u||
       x>dw||y>dh||w>dw-x||h>dh-y||dw>SIZE_MAX/sizeof(uint32_t)/dh||
       stride>SIZE_MAX/sizeof(uint32_t)/sh)return 0;
    p->src=src;p->dst=dst;p->sw=sw;p->sh=sh;p->stride=stride;
    p->dw=dw;p->dh=dh;p->x=x;p->y=y;p->w=w;p->h=h;
    p->factor=avp_scale_integer_factor_r749(sw,w);
    if(!p->factor && sw!=w)for(unsigned i=0;i<w;i++)p->samples[i]=(unsigned)((uint64_t)i*sw/w);
    return 1;
}
static inline void avp_fullscreen_scale_rows_r613(void *context,unsigned first,unsigned last)
{
    const AvpFullscreenScaleR613 *p=context;
    unsigned prev=~0u;
    for(unsigned row=first;row<last;row++){
        uint32_t *out=p->dst+(size_t)row*p->dw;
        if(row<p->y||row-p->y>=p->h){memset(out,0,(size_t)p->dw*4u);continue;}
        const unsigned sy=(unsigned)((uint64_t)(row-p->y)*p->sh/p->h);
        if(sy==prev){memcpy(out,out-p->dw,(size_t)p->dw*4u);continue;}
        if(p->x)memset(out,0,(size_t)p->x*4u);
        const unsigned right=p->dw-p->x-p->w;
        if(right)memset(out+p->x+p->w,0,(size_t)right*4u);
        const uint32_t *in=p->src+(size_t)sy*p->stride;
        out+=p->x;
        if(p->sw==p->w)memcpy(out,in,(size_t)p->w*4u);
        else if(p->factor)avp_scale_integer_row_r749(in,out,p->sw,p->factor);
        else for(unsigned i=0;i<p->w;i++)out[i]=in[p->samples[i]];
        prev=sy;
    }
}
#ifndef _WIN32
int avp_fullscreen_scale_parallel_r613(const uint32_t *src,unsigned sw,unsigned sh,
    unsigned stride,uint32_t *dst,unsigned dw,unsigned dh,unsigned x,unsigned y,unsigned w,unsigned h);
#endif
#endif
