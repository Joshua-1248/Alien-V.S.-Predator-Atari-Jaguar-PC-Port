#define _POSIX_C_SOURCE 200809L
#include "../thermal_vision.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static u32 rng=587;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void fill(u32 *m,u32 *src,size_t n,unsigned p){
    for(size_t k=0;k<n;k++){
        src[k]=rnd();u32 v=rnd()|1u;
        m[k]=p==0?0:p==1?v:p==2?((rnd()>>31)?v:0):p==3?(((k/128u)&1u)?v:0):p==4?((rnd()>>24)<3u?v:0):((k%1024u==0)?0:v);
    }
}
int main(void){
    const size_t n=3840u*1440u;u32 *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4),*m=malloc(n*4);assert(src&&a&&b&&m);
    unsigned long long checks=0;
    const unsigned dims[][2]={{1,1},{159,3},{319,64},{320,63},{320,64},{321,65},{320,228},{853,607},{1280,720},{1920,1080},{2560,1440},{3840,1080}};
    for(unsigned style=0;style<=4;style++){
        for(unsigned d=0;d<sizeof dims/sizeof dims[0];d++)for(unsigned p=0;p<6;p++){
            unsigned w=dims[d][0],h=dims[d][1];size_t z=(size_t)w*h;
            fill(m,src,z,p);memcpy(a,src,z*4);memcpy(b,src,z*4);
            avp_predator_background_composite_rgb16(a,m,w,h,style);avp_predator_background_sampled_luma_r587(b,m,w,h,style);
            assert(!memcmp(a,b,z*4));checks+=z;
        }
    }
    /* Every RGB input once, native width (no repeated or skipped samples). */
    for(unsigned style=1;style<=2;style++)for(unsigned base=0;base<0x1000000u;base+=320u*256u){
        size_t z=320u*256u;for(size_t k=0;k<z;k++){src[k]=(base+(u32)k)&0xffffffu;m[k]=0;}
        memcpy(a,src,z*4);memcpy(b,src,z*4);
        avp_predator_background_composite_rgb16(a,m,320,256,style);avp_predator_background_sampled_luma_r587(b,m,320,256,style);
        assert(!memcmp(a,b,z*4));checks+=z;
    }
    u32 pixel=0xa5123456u,mask=0;
    avp_predator_background_sampled_luma_r587(&pixel,&mask,1,1,0);assert(pixel==0xa5123456u);
    avp_predator_background_sampled_luma_r587(&pixel,NULL,1,1,2);assert(pixel==0xa5123456u);
    avp_predator_background_sampled_luma_r587(NULL,&mask,1,1,2);
    printf("PASS %llu exact pixel comparisons\n",checks);fflush(stdout);
    if(!getenv("NO_BENCH"))for(unsigned style=1;style<=2;style++)for(unsigned p=0;p<6;p++){
        size_t z=2560u*1440u;fill(m,src,z,p);double best[2]={1e9,1e9};
        for(unsigned j=0;j<6;j++)for(unsigned opt=0;opt<2;opt++){
            memcpy(a,src,z*4);double t=now();
            if(opt)avp_predator_background_sampled_luma_r587(a,m,2560,1440,style);
            else avp_predator_background_composite_rgb16(a,m,2560,1440,style);
            double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("style=%u pattern=%u R586=%.3f ms R587=%.3f ms speedup=%.3fx\n",style,p,best[0],best[1],best[0]/best[1]);
    }
    free(src);free(a);free(b);free(m);return 0;
}
