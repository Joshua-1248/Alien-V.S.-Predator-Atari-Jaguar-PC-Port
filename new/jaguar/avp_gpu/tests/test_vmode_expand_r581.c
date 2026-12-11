#define _DEFAULT_SOURCE 1
#include "../software_renderer.c"
#include <assert.h>
#include <stdio.h>
#include <time.h>
static u32 seed=581;static u32 rnd(void){seed=seed*1664525u+1013904223u;return seed;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
    u32 a[8196],b[8196],samples[320];unsigned bounds[321];unsigned long long checks=0;
    for(unsigned spans=160;spans<=320;spans+=160){
        for(unsigned w=1;w<=8192;w++){
            avp_pred_vmode_span_bounds(bounds,w,spans);
            for(unsigned i=0;i<spans;i++)samples[i]=rnd();
            a[0]=b[0]=0xdeadbeef;a[w+1]=b[w+1]=0xcafebabe;
            avp_pred_vmode_expand_row(a+1,samples,spans,bounds);
            avp_r581_expand_row(b+1,samples,spans,w,bounds);
            assert(!memcmp(a,b,(w+2)*sizeof(u32)));checks+=w;
        }
    }
    printf("PASS %llu exact output pixels and guards\n",checks);
    if(getenv("NO_BENCH"))return 0;
    const unsigned widths[]={1280,1920,2560,3840};
    for(unsigned d=0;d<4;d++)for(unsigned spans=160;spans<=320;spans+=160){
        unsigned w=widths[d],h=1440;size_t n=(size_t)w*h;
        unsigned kscale=w/spans;if(kscale!=4&&kscale!=6&&kscale!=8&&kscale!=12&&kscale!=16)continue;
        u32 *out=malloc(n*4),*src=malloc((size_t)h*spans*4);assert(out&&src);
        for(size_t i=0;i<(size_t)h*spans;i++)src[i]=rnd();avp_pred_vmode_span_bounds(bounds,w,spans);
        double best[2]={1e9,1e9};volatile u32 sum=0;
        for(unsigned k=0;k<10;k++)for(unsigned op=0;op<2;op++){
            double t=now();
            for(unsigned y=0;y<h;y++){
                if(op)avp_r581_expand_row(out+(size_t)y*w,src+(size_t)y*spans,spans,w,bounds);
                else avp_pred_vmode_expand_row(out+(size_t)y*w,src+(size_t)y*spans,spans,bounds);
            }
            double ms=(now()-t)*1000;if(k&&ms<best[op])best[op]=ms;
            for(size_t i=0;i<n;i+=997)sum+=out[i];
        }
        printf("width=%u spans=%u %.3f -> %.3f ms %.3fx checksum=%u\n",w,spans,best[0],best[1],best[0]/best[1],sum);free(out);free(src);
    }
}
