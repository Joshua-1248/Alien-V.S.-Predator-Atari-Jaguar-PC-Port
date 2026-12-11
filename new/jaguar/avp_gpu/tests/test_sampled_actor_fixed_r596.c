#define _POSIX_C_SOURCE 200809L
#include "../thermal_vision.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static u32 rng=586;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void fill(u32 *r,u32 *src,size_t n,unsigned p){
    for(size_t k=0;k<n;k++){
        src[k]=rnd();u32 v=rnd()|1u;
        r[k]=p==0?0:p==1?v:p==2?((rnd()>>31)?v:0):p==3?(((k/128u)&1u)?v:0):p==4?((rnd()>>24)<3u?v:0):((k%1024u==0)?v:0);
    }
}
int main(void){
    const size_t n=2560u*1440u;u32 *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4),*r=malloc(n*4);assert(src&&a&&b&&r);
    unsigned long long checks=0;
    const unsigned dims[][2]={{1,1},{159,3},{319,64},{320,63},{320,64},{321,65},{320,228},{853,607},{1280,720},{1920,1080},{2560,1440},{1280,65},{1920,65},{3840,65}};
    for(unsigned style=1;style<=3;style++)for(unsigned mode=2;mode<=6;mode+=4){
        for(unsigned d=0;d<sizeof dims/sizeof dims[0];d++)for(unsigned p=0;p<6;p++){
            unsigned w=dims[d][0],h=dims[d][1];size_t z=(size_t)w*h;
            fill(r,src,z,p);memcpy(a,src,z*4);memcpy(b,src,z*4);
            avp_thermal_composite_vmode(r,a,w,h,mode,style);avp_thermal_composite_fixed_r596(r,b,w,h,mode,style);
            assert(!memcmp(a,b,z*4));checks+=z;
        }
        for(size_t k=0;k<65536u;k++){r[k]=(u32)(k%256u)<<24|(u32)(k/256u);src[k]=rnd();}
        memcpy(a,src,65536u*4);memcpy(b,src,65536u*4);
        avp_thermal_composite_vmode(r,a,512,128,mode,style);avp_thermal_composite_fixed_r596(r,b,512,128,mode,style);
        assert(!memcmp(a,b,65536u*4));checks+=65536u;
    }
    u32 pixel=0xa5123456u,record=0xff012345u;
    avp_thermal_composite_fixed_r596(&record,&pixel,1,1,4,1);assert(pixel==0xa5123456u);
    avp_thermal_composite_fixed_r596(&record,&pixel,1,1,6,0);assert(pixel==0xa5123456u);
    avp_thermal_composite_fixed_r596(NULL,&pixel,1,1,6,1);assert(pixel==0xa5123456u);
    avp_thermal_composite_fixed_r596(&record,NULL,1,1,6,1);
    printf("PASS %llu exact pixel comparisons\n",checks);
    if(!getenv("NO_BENCH"))for(unsigned style=1;style<=3;style++)for(unsigned p=0;p<6;p++){
        fill(r,src,n,p);double best[2]={1e9,1e9};
        for(unsigned j=0;j<6;j++)for(unsigned opt=0;opt<2;opt++){
            memcpy(a,src,n*4);double t=now();
            if(opt)avp_thermal_composite_fixed_r596(r,a,2560,1440,6,style);
            else avp_thermal_composite_sampled_r586(r,a,2560,1440,6,style);
            double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("style=%u pattern=%u R595=%.3f ms R596=%.3f ms speedup=%.3fx\n",style,p,best[0],best[1],best[0]/best[1]);
    }
    free(src);free(a);free(b);free(r);return 0;
}
