#include "../scanline_fast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
static uint32_t state=0x9182a637u;
static uint32_t rnd(void){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static void check(const AvpPcScanlines *s,uint32_t *a,uint32_t *b,const uint32_t *src,
                  unsigned p,unsigned w,unsigned h,unsigned offset,size_t n,int dispatch)
{
    memcpy(a,src,n*sizeof(*a));memcpy(b,src,n*sizeof(*b));
    avp_scanline_apply(s,a+offset,p,w,h);
    if(dispatch)avp_micro_scanline_apply(s,b+offset,p,w,h);
    else avp_micro_scanline_apply_cycle(s,b+offset,p,w,h);
    assert(!memcmp(a,b,n*sizeof(*a)));
}
int main(void)
{
    enum{P=173,H=37};size_t n=P*H+8u;
    uint32_t *src=malloc(n*4u),*a=malloc(n*4u),*b=malloc(n*4u);assert(src&&a&&b);
    for(size_t i=0;i<n;i++)src[i]=rnd();
    size_t cases=0,pixels=0;
    for(unsigned style=0;style<12;style++)for(unsigned t=1;t<=16;t++)for(unsigned sp=1;sp<=16;sp++)
    for(unsigned phase=0;phase<=31;phase+=7)for(unsigned strength=1;strength<=100;strength+=33){
        AvpPcScanlines s={1,style,t,sp,strength,phase};
        unsigned w=1+rnd()%P,h=1+rnd()%H,off=rnd()%4;
        check(&s,a,b,src,P,w,h,off,n,0);cases++;pixels+=(size_t)w*h;
    }
    free(src);free(a);free(b);
    const unsigned sizes[][2]={{1279,720},{1280,719},{1280,720},{1920,1080},{2561,1441},{3840,2160}};
    for(unsigned d=0;d<sizeof(sizes)/sizeof(sizes[0]);d++){
        unsigned w=sizes[d][0],h=sizes[d][1],p=w+5; n=(size_t)p*h+8u;
        src=malloc(n*4u);a=malloc(n*4u);b=malloc(n*4u);assert(src&&a&&b);
        for(size_t i=0;i<n;i++)src[i]=rnd();
        for(unsigned style=0;style<12;style++){
            AvpPcScanlines s={1,style,1u+(style+d*3u)%16u,1u+(style*7u+d*5u)%16u,1u+(style*23u+d)%100u,(style*17u+d)%32u};
            check(&s,a,b,src,p,w,h,1u+(style%3u),n,1);cases++;pixels+=(size_t)w*h;
        }
        AvpPcScanlines s=avp_scanline_defaults();check(&s,a,b,src,p,w,h,2,n,1);cases++;pixels+=(size_t)w*h;
        free(src);free(a);free(b);
    }
    printf("PASS: %zu cases, %zu rendered pixels; all patterns, odd widths, guard margins and dispatch boundaries\n",cases,pixels);
    return 0;
}
