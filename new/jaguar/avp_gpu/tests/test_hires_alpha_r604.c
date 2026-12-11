#define _POSIX_C_SOURCE 200809L
#include "../hires_alpha_blend.h"
#include "../hires_alpha_blend_r604.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint32_t rng=0x604cafe;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double sec(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
#define N (1024u*720u)
static uint32_t bg[N],fg[N],out[2][N];
static unsigned alpha[N];
static __attribute__((noinline)) void old(void){for(size_t i=0;i<N;i++)out[0][i]=avp_gpu_hires_alpha_blend(bg[i],fg[i],alpha[i]);}
static __attribute__((noinline)) void fast(void){for(size_t i=0;i<N;i++)out[1][i]=avp_hires_alpha_blend_r604(bg[i],fg[i],alpha[i]);}
int main(void){
    uint64_t count=0;
    for(unsigned a=0;a<=256;a++)for(unsigned f=0;f<256;f++)for(unsigned b=0;b<256;b++){
        uint32_t x=(rnd()&0xff000000u)|(b<<16)|((255-b)<<8)|((b+79)&255u);
        uint32_t y=(rnd()&0xff000000u)|(f<<16)|((255-f)<<8)|((f+113)&255u);
        assert(avp_gpu_hires_alpha_blend(x,y,a)==avp_hires_alpha_blend_r604(x,y,a));count++;
    }
    for(unsigned i=0;i<1000000;i++){
        uint32_t x=rnd(),y=rnd();unsigned a=rnd()%300u;
        assert(avp_gpu_hires_alpha_blend(x,y,a)==avp_hires_alpha_blend_r604(x,y,a));count++;
    }
    printf("PASS %llu exact alpha/color comparisons\n",(unsigned long long)count);
    if(getenv("NO_BENCH"))return 0;
    const char *names[]={"partial","mixed","mostly opaque"};
    for(int k=0;k<3;k++){
        for(size_t i=0;i<N;i++){bg[i]=rnd();fg[i]=rnd();alpha[i]=k==0?1+rnd()%254:k==1?rnd()%256:(rnd()%8?255:1+rnd()%254);}
        double best[2]={1e9,1e9};
        for(int j=0;j<8;j++){
            int p=j%2;double s=sec();
            for(int i=0;i<100;i++)(p?fast:old)();
            double t=(sec()-s)*10;if(t<best[p])best[p]=t;
            assert(out[p][N-1]==avp_gpu_hires_alpha_blend(bg[N-1],fg[N-1],alpha[N-1]));
        }
        assert(!memcmp(out[0],out[1],sizeof out[0]));
        printf("%s old %.4f ms new %.4f ms speedup %.2fx\n",names[k],best[0],best[1],best[0]/best[1]);
    }
}
