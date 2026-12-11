#define _POSIX_C_SOURCE 200809L
#include "../vision_coverage_r537.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint32_t seed=592;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void fill(uint32_t *h,uint32_t *c,size_t n,unsigned p){
    for(size_t i=0;i<n;i++){
        uint32_t r=rnd(),q=rnd();c[i]=rnd();
        int live=p==0?0:p==1?1:p==2?(r>>31)!=0:p==3?((i/128u)&1u)!=0:p==4?(r&255u)<3u:p==5?i%1024u==0:1;
        h[i]=live?(p==6?(q&0xffffffu)|1u:q|1u):0u;
    }
}
__attribute__((noinline)) static void baseline(uint32_t *h,const uint32_t *c,size_t n){avp_vision_heat_refresh(h,c,n);}
__attribute__((noinline)) static void optimized(uint32_t *h,const uint32_t *c,size_t n){avp_vision_heat_refresh_r592(h,c,n);}
int main(void){
    const size_t n=2560u*1440u,bytes=(n+16)*4;
    uint32_t *h=malloc(bytes),*c=malloc(bytes),*a=malloc(bytes),*b=malloc(bytes),*orig=malloc(bytes);assert(h&&c&&a&&b&&orig);
    unsigned long long checks=0;
    const size_t sizes[]={0,1,2,3,4,5,7,8,9,15,16,17,63,64,65,319,320,321,4095,4096,4097,320u*228,853u*607,1920u*1080,n};
    for(unsigned d=0;d<sizeof sizes/sizeof sizes[0];d++)for(unsigned p=0;p<7;p++)for(unsigned off=0;off<4;off++){
        size_t z=sizes[d],len=z+8;unsigned co=(off+d)%4;fill(h,c,len,p);memcpy(a,h,len*4);memcpy(b,h,len*4);memcpy(orig,c,len*4);
        baseline(a+off,c+co,z);optimized(b+off,c+co,z);
        assert(!memcmp(a,b,len*4)&&!memcmp(c,orig,len*4));checks+=z;
    }
    for(unsigned pattern=0;pattern<256;pattern++)for(unsigned intensity=0;intensity<256;intensity++){
        for(unsigned i=0;i<8;i++){h[i]=(pattern>>i)&1u?(intensity<<24)|1u:0u;c[i]=rnd();}
        memcpy(a,h,32);memcpy(b,h,32);baseline(a,c,8);optimized(b,c,8);assert(!memcmp(a,b,32));checks+=8;
    }
    printf("PASS %llu exact heat records, source and guards unchanged\n",checks);
    if(!getenv("NO_BENCH"))for(unsigned p=0;p<7;p++){
        fill(h,c,n,p);double best[2]={1e9,1e9};
        for(unsigned j=0;j<10;j++)for(unsigned k=0;k<2;k++){
            unsigned opt=(j+k)&1;memcpy(a,h,n*4);double t=now();
            if(opt)optimized(a,c,n);else baseline(a,c,n);
            double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("pattern=%u R591=%.3f ms R592=%.3f ms speedup=%.3fx\n",p,best[0],best[1],best[0]/best[1]);
    }
    free(h);free(c);free(a);free(b);free(orig);return 0;
}
