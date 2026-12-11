#define _POSIX_C_SOURCE 200809L
#include "../hud_coverage_r541.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint32_t rng=591;static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void fill(uint32_t *h,uint32_t *b,size_t n,unsigned p){
    for(size_t i=0;i<n;i++){
        uint32_t r=rnd(),q=rnd();b[i]=q;
        h[i]=p==0?0:p==1?1:p==2?(r>>31?1u:q|2u):p==3?((i/128u)&1u?1u:q|2u):p==4?((r>>24)<3u?1u:q|2u):p==5?(i%1024u==0?1u:0u):(q|2u);
    }
}
#if defined(__GNUC__)
__attribute__((noinline))
#endif
static void baseline(uint32_t *h,uint32_t *b,size_t n){avp_hud_coverage_resolve(h,b,n);}
#if defined(__GNUC__)
__attribute__((noinline))
#endif
static void optimized(uint32_t *h,uint32_t *b,size_t n){avp_hud_coverage_resolve_r591(h,b,n);}
int main(void){
    const size_t n=2560u*1440u,bytes=(n+16)*4;
    uint32_t *h=malloc(bytes),*b=malloc(bytes),*ha=malloc(bytes),*hb=malloc(bytes),*ba=malloc(bytes),*bb=malloc(bytes);assert(h&&b&&ha&&hb&&ba&&bb);
    unsigned long long checks=0;
    const size_t sizes[]={0,1,2,3,4,5,7,8,9,15,16,17,63,64,65,319,320,321,4095,4096,4097,320u*228,853u*607,1920u*1080,n};
    for(unsigned d=0;d<sizeof sizes/sizeof sizes[0];d++)for(unsigned p=0;p<7;p++)for(unsigned bg=0;bg<2;bg++){
        size_t z=sizes[d],len=z+8,off=(d+p)%4;fill(h,b,len,p);memcpy(ha,h,len*4);memcpy(hb,h,len*4);memcpy(ba,b,len*4);memcpy(bb,b,len*4);
        baseline(ha+off,bg?ba+off:NULL,z);optimized(hb+off,bg?bb+off:NULL,z);
        assert(!memcmp(ha,hb,len*4)&&!memcmp(ba,bb,len*4));checks+=z;
    }
    for(unsigned pattern=0;pattern<256;pattern++){
        for(unsigned i=0;i<8;i++){h[i]=(pattern>>i)&1u?1u:0xff001234u;b[i]=rnd();}
        memcpy(ha,h,32);memcpy(hb,h,32);memcpy(ba,b,32);memcpy(bb,b,32);
        baseline(ha,ba,8);optimized(hb,bb,8);assert(!memcmp(ha,hb,32)&&!memcmp(ba,bb,32));checks+=8;
    }
    optimized(NULL,NULL,0);optimized(NULL,b,8);
    printf("PASS %llu exact heat and background record pairs\n",checks);
    if(!getenv("NO_BENCH"))for(unsigned bg=0;bg<2;bg++)for(unsigned p=0;p<7;p++){
        fill(h,b,n,p);double best[2]={1e9,1e9};
        for(unsigned j=0;j<8;j++)for(unsigned k=0;k<2;k++){
            unsigned opt=(j+k)&1;memcpy(ha,h,n*4);memcpy(ba,b,n*4);double t=now();
            if(opt)optimized(ha,bg?ba:NULL,n);else baseline(ha,bg?ba:NULL,n);
            double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("background=%u pattern=%u R590=%.3f ms R591=%.3f ms speedup=%.3fx\n",bg,p,best[0],best[1],best[0]/best[1]);
    }
    free(h);free(b);free(ha);free(hb);free(ba);free(bb);return 0;
}
