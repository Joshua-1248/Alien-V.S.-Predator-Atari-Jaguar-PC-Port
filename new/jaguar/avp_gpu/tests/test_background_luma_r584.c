#define _POSIX_C_SOURCE 200809L
#include "../thermal_vision.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static u32 rng=584;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
    const size_t n=2560u*1440u;u32 *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4),*mask=malloc(n*4);assert(src&&a&&b&&mask);
    unsigned long long checks=0;
    /* All 24-bit colors, arbitrary high bytes, both depth-independent styles. */
    memset(mask,0,n*4);
    for(unsigned style=1;style<=2;style++)for(unsigned off=0;off<(1u<<24);){
        unsigned count=(1u<<24)-off;if(count>n)count=(unsigned)n;
        for(unsigned i=0;i<count;i++)a[i]=b[i]=(off+i)|0xa5000000u;
        avp_predator_background_composite_full(a,mask,NULL,count,1,style,0);
        avp_predator_background_composite_luma_r584(b,mask,count,1,style);
        assert(!memcmp(a,b,count*4));checks+=count;off+=count;
    }
    const unsigned dims[][2]={{1,1},{31,17},{320,228},{853,607},{1920,1080},{2560,1440}};
    for(unsigned d=0;d<sizeof dims/sizeof dims[0];d++)for(unsigned style=1;style<=2;style++)for(unsigned pattern=0;pattern<4;pattern++){
        unsigned w=dims[d][0],h=dims[d][1];size_t z=(size_t)w*h;
        for(size_t k=0;k<z;k++){src[k]=rnd();mask[k]=pattern==0?0:pattern==1?0xffffffffu:pattern==2?(rnd()>>31):((k/128u)&1u);}
        memcpy(a,src,z*4);memcpy(b,src,z*4);
        avp_predator_background_composite_full(a,mask,NULL,w,h,style,0);
        avp_predator_background_composite_luma_r584(b,mask,w,h,style);
        assert(!memcmp(a,b,z*4));for(size_t k=0;k<z;k++)if(mask[k])assert(b[k]==src[k]);checks+=z;
    }
    /* Unsupported style and empty/null inputs must do no writes. */
    u32 pixel=0xa5123456u,clear=0;avp_predator_background_composite_luma_r584(&pixel,&clear,1,1,3);assert(pixel==0xa5123456u);
    avp_predator_background_composite_luma_r584(&pixel,&clear,0,1,2);assert(pixel==0xa5123456u);
    avp_predator_background_composite_luma_r584(NULL,&clear,1,1,2);
    avp_predator_background_composite_luma_r584(&pixel,NULL,1,1,2);
    printf("PASS %llu exact pixel comparisons\n",checks);
    if(!getenv("NO_BENCH"))for(unsigned style=1;style<=2;style++)for(unsigned pattern=0;pattern<3;pattern++){
        for(size_t k=0;k<n;k++){src[k]=rnd();mask[k]=pattern==0?0:pattern==1?(rnd()>>31):((k/128u)&1u);}
        double best[2]={1e9,1e9};
        for(unsigned j=0;j<8;j++)for(unsigned opt=0;opt<2;opt++){
            memcpy(a,src,n*4);double t=now();
            if(opt)avp_predator_background_composite_luma_r584(a,mask,2560,1440,style);
            else avp_predator_background_composite_full(a,mask,NULL,2560,1440,style,0);
            double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("style=%u pattern=%u R583=%.3f ms R584=%.3f ms speedup=%.3fx\n",style,pattern,best[0],best[1],best[0]/best[1]);
    }
    free(src);free(a);free(b);free(mask);return 0;
}
