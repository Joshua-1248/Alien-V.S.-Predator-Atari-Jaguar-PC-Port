#include "pc/pc_vignette.h"
#include "../vignette_fast.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t state=0xa505ee1u;
static uint32_t rnd(void){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static uint64_t compared;
/* Independent scalar oracle: individual RGB channels and alpha semantics. */
static uint32_t dark(uint32_t p,unsigned weight,unsigned strength){
    unsigned a=(weight*strength+50u)/100u;
    if(!a)return p;
    unsigned b=256u-a;
    return ((((p>>16)&255u)*b>>8)<<16)|((((p>>8)&255u)*b>>8)<<8)|((p&255u)*b>>8);
}
static void oracle(const AvpPcVignetteMask *m,uint32_t *p,unsigned pitch,unsigned x,unsigned y,unsigned w,unsigned h,unsigned strength){
    if(!strength||strength>100u)return;
    for(unsigned r=0;r<h;r++)for(unsigned c=0;c<w;c++){
        size_t at=(size_t)(y+r)*pitch+x+c;
        p[at]=dark(p[at],m->weights[(size_t)r*w+c],strength);
    }
}
static void compare(AvpPcVignetteMask *m,unsigned w,unsigned h,unsigned strength,int enabled,int no_spans){
    unsigned pitch=w+19u,fh=h+6u,x=3u+(strength%8u),y=3u;
    size_t n=(size_t)pitch*fh;
    uint32_t *a=malloc(n*4u),*b=malloc(n*4u);
    assert(a&&b&&avp_pc_vignette_prepare(m,w,h));
    if(no_spans){free(m->left_count);free(m->right_count);m->left_count=m->right_count=NULL;m->span_valid=0;}
    for(size_t i=0;i<n;i++)a[i]=b[i]=rnd();
    for(unsigned frame=0;frame<2u;frame++){
        oracle(m,a,pitch,x,y,w,h,strength);
        avp_pc_vignette_apply_micro(m,b,pitch,pitch-1u,fh,x,y,w,h,strength,enabled);
        assert(!memcmp(a,b,n*4u));
        compared+=(uint64_t)w*h;
    }
    free(a);free(b);
}
int main(void){
    /* Prove the integer division over the complete input range. */
    for(unsigned n=0;n<=25550u;n++)assert(n/100u==((n*5243u)>>19));
#if defined(__linux__) && defined(__SSE2__) && defined(__x86_64__)
    /* Every weight/strength combination with nonzero opacity; arbitrary
     * RGB and alpha, multiple vector lanes, and every tail length. */
    for(unsigned s=1;s<=100;s++)for(unsigned w=0;w<256;w++){
        if(!( (w*s+50u)/100u))continue;
        uint8_t mask[32];uint32_t a[32],b[32];
        for(unsigned k=0;k<32;k++){mask[k]=(uint8_t)w;a[k]=b[k]=rnd();}
        unsigned start=w%4u,end=24u+w%8u;
        unsigned at=avp_micro_vignette_span(b,mask,start,end,s);
        assert(at>=start&&at<=end&&end-at<8u);
        for(unsigned k=start;k<at;k++)a[k]=dark(a[k],w,s);
        assert(!memcmp(a,b,sizeof(a)));compared+=at-start;
    }
#endif
    static const unsigned dims[][2]={{1,1},{7,3},{320,228},{639,67},{640,73},{641,361},{853,480},{1280,720},{1921,1081},{2560,1440},{3840,2160},{640,1},{640,640}};
    AvpPcVignetteMask m={0};
    for(unsigned i=0;i<sizeof(dims)/sizeof(dims[0]);i++){
        unsigned w=dims[i][0],h=dims[i][1];
        for(unsigned s=0;s<=100;s+=(w*h<500000u?1u:10u))compare(&m,w,h,s,1,0);
        compare(&m,w,h,67,0,0);compare(&m,w,h,67,1,1);
        compare(&m,w,h,101,1,0);
    }
    avp_pc_vignette_destroy(&m);
    puts("R505 vignette exact division, alpha, vector tails, guard pitch, resizing, disabled and allocation fallback PASS");
    printf("%llu pixel comparisons\n",(unsigned long long)compared);
    return 0;
}
