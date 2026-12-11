#define _POSIX_C_SOURCE 200809L
#include "../rgb_clut_r578.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
static u32 reference(u32 a,u32 z,unsigned w,unsigned iw){
    const unsigned r=(((a>>16)&255u)*iw+((z>>16)&255u)*w+128u)>>8;
    const unsigned g=(((a>>8)&255u)*iw+((z>>8)&255u)*w+128u)>>8;
    const unsigned b=((a&255u)*iw+(z&255u)*w+128u)>>8;
    return (r<<16)|(g<<8)|b;
}
static u8 q[131072];static u32 rgb[65536];
static void old_span(u32 *px,size_t n,const AvpR578Clut *p){
    const unsigned w=p->blend.weight,iw=256u-w;
    for(size_t i=0;i<n;i++){
        const u32 c=px[i];const u16 base=avp_micro_damage_base(c,q);
        const u32 a=p->blend.previous?rgb[avp_r577_clut_word(&p->previous,base)]:c;
        const u32 z=p->blend.current?rgb[avp_r577_clut_word(&p->current,base)]:c;
        px[i]=reference(a,z,w,iw);
    }
}
static u32 rng=583;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
    unsigned long long checks=0;
    for(unsigned w=0;w<=256;w++)for(unsigned a=0;a<256;a++)for(unsigned b=0;b<256;b++){
        u32 x=0xa5000000u|(a<<16)|((255-a)<<8)|b;
        u32 y=0x5a000000u|(b<<16)|(a<<8)|(255-b);
        assert(reference(x,y,w,256-w)==avp_r583_rgb_lerp(x,y,w,256-w));checks++;
    }
    printf("PASS %llu packed blend cases\n",checks);
    const size_t n=2560u*1440u;u32 *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4);assert(src&&a&&b);
    for(size_t i=0;i<sizeof q;i++)q[i]=rnd()>>24;
    for(unsigned i=0;i<65536;i++)rgb[i]=avp_native_cry_rgb((u16)i);
    const AvpDamagePresentationBlend blends[]={{0,0x7121,128},{0x7121,0,127},{0x1234,0x8f80,193}};
    for(unsigned pattern=0;pattern<2;pattern++){
        for(size_t i=0;i<n;i++)src[i]=pattern?0xa5805040u:rnd();
        for(unsigned k=0;k<3;k++){
            AvpR578Clut p;avp_r578_init(&p,blends[k]);
            memcpy(a,src,n*4);memcpy(b,src,n*4);old_span(a,n,&p);avp_r578_rgb_span(b,n,&p,q,rgb);assert(!memcmp(a,b,n*4));
            if(!getenv("NO_BENCH")){
                double best[2]={1e9,1e9};
                for(unsigned j=0;j<9;j++)for(unsigned opt=0;opt<2;opt++){
                    memcpy(a,src,n*4);double t=now();
                    if(opt)avp_r578_rgb_span(a,n,&p,q,rgb);else old_span(a,n,&p);
                    double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
                }
                printf("pattern=%u mode=%u R582=%.3f ms R583=%.3f ms speedup=%.3fx\n",pattern,k,best[0],best[1],best[0]/best[1]);
            }
        }
    }
    printf("PASS %zu span pixel comparisons\n",n*6);free(src);free(a);free(b);
}
