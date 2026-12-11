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
        avp_predator_background_blocks_r596(b,mask,count,1,style);
        assert(!memcmp(a,b,count*4));checks+=count;off+=count;
    }
    const unsigned dims[][2]={{1,1},{31,17},{320,228},{853,607},{1920,1080},{2560,1440},{1280,65},{1920,65},{3840,65}};
    for(unsigned d=0;d<sizeof dims/sizeof dims[0];d++)for(unsigned style=1;style<=2;style++)for(unsigned pattern=0;pattern<6;pattern++){
        unsigned w=dims[d][0],h=dims[d][1];size_t z=(size_t)w*h;
        for(size_t k=0;k<z;k++){src[k]=rnd();mask[k]=pattern==0?0:pattern==1?0xffffffffu:pattern==2?(rnd()>>31):pattern==3?((k/128u)&1u):pattern==4?((rnd()>>24)<3u?0xfedcba98u:0):((k%1024u)?0x80000000u:0);}
        memcpy(a,src,z*4);memcpy(b,src,z*4);
        avp_predator_background_composite_full(a,mask,NULL,w,h,style,0);
        avp_predator_background_blocks_r596(b,mask,w,h,style);
        assert(!memcmp(a,b,z*4));for(size_t k=0;k<z;k++)if(mask[k])assert(b[k]==src[k]);checks+=z;
    }
    /* Unaligned starts, all coverage patterns, tails, and arbitrary mask words. */
    for(unsigned style=1;style<=2;style++)for(unsigned pat=0;pat<256u;pat++){
        const unsigned off=pat%4u,len=4096u+pat%4u,total=off+len+4u;
        for(unsigned k=0;k<total;k++){src[k]=rnd();mask[k]=rnd()|1u;}
        for(unsigned j=0;j<8u;j++)if(pat&(1u<<j))mask[off+len-8u+j]=0;
        memcpy(a,src,total*4);memcpy(b,src,total*4);
        avp_predator_background_composite_luma_r584(a+off,mask+off,len,1,style);
        avp_predator_background_blocks_r596(b+off,mask+off,len,1,style);
        assert(!memcmp(a,b,total*4));checks+=len;
    }
    /* Unsupported style and empty/null inputs must do no writes. */
    u32 pixel=0xa5123456u,clear=0;avp_predator_background_blocks_r596(&pixel,&clear,1,1,3);assert(pixel==0xa5123456u);
    avp_predator_background_blocks_r596(&pixel,&clear,0,1,2);assert(pixel==0xa5123456u);
    avp_predator_background_blocks_r596(NULL,&clear,1,1,2);
    avp_predator_background_blocks_r596(&pixel,NULL,1,1,2);
    printf("PASS %llu exact pixel comparisons\n",checks);
    if(!getenv("NO_BENCH"))for(unsigned style=1;style<=2;style++)for(unsigned pattern=0;pattern<6;pattern++){
        for(size_t k=0;k<n;k++){src[k]=rnd();mask[k]=pattern==0?0:pattern==1?(rnd()>>31):pattern==2?((k/128u)&1u):pattern==3?0xffffffffu:pattern==4?((rnd()>>24)<3u?0xfedcba98u:0):((k%1024u)?0x80000000u:0);}
        double best[2]={1e9,1e9};
        for(unsigned j=0;j<8;j++)for(unsigned opt=0;opt<2;opt++){
            memcpy(a,src,n*4);double t=now();
            if(opt)avp_predator_background_blocks_r596(a,mask,2560,1440,style);
            else avp_predator_background_composite_luma_r584(a,mask,2560,1440,style);
            double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("style=%u pattern=%u R595=%.3f ms R596=%.3f ms speedup=%.3fx\n",style,pattern,best[0],best[1],best[0]/best[1]);
    }
    free(src);free(a);free(b);free(mask);return 0;
}
