#define _POSIX_C_SOURCE 200809L
#include "../thermal_vision.h"
#include <assert.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static u32 rng=596;static u32 rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void apply(unsigned path,unsigned opt,u32 *scene,const u32 *m,const float *d,unsigned w,unsigned h){
    if(path==0){if(opt)avp_thermal_composite_fixed_r596(m,scene,w,h,6,1);else avp_thermal_composite_sampled_r586(m,scene,w,h,6,1);}
    else if(path==1){if(opt)avp_predator_background_fixed_r596(scene,m,w,h,2);else avp_predator_background_sampled_luma_r587(scene,m,w,h,2);}
    else{if(opt)avp_predator_infrared_fixed_r596(scene,m,d,w,h,0);else avp_predator_infrared_sampled_r590(scene,m,d,w,h,0);}
}
int main(void){
    const unsigned dims[][2]={{1280,720},{1920,1080},{2560,1440},{3840,1080}};
    const size_t nmax=3840u*1080u;u32 *a=malloc(nmax*4),*b=malloc(nmax*4),*src=malloc(nmax*4),*m=malloc(nmax*4);float *d=malloc(nmax*sizeof *d);assert(a&&b&&src&&m&&d);
    unsigned long long checks=0;
    for(unsigned i=0;i<4;i++)for(unsigned path=0;path<3;path++)for(unsigned pat=0;pat<3;pat++){
        unsigned w=dims[i][0],h=dims[i][1];size_t n=(size_t)w*h;
        for(size_t k=0;k<n;k++){src[k]=rnd();m[k]=pat==0?0:pat==1?(rnd()|1u):((rnd()>>31)?(rnd()|1u):0);d[k]=k%3?FLT_MAX:1.0f+(float)(rnd()>>8)*(4.0f/16777216.0f);}
        memcpy(a,src,n*4);memcpy(b,src,n*4);apply(path,0,a,m,d,w,h);apply(path,1,b,m,d,w,h);assert(!memcmp(a,b,n*4));checks+=n;
        double best[2]={1e9,1e9};
        for(unsigned j=0;j<6;j++)for(unsigned k=0;k<2;k++){
            unsigned opt=(j+k)&1u;memcpy(a,src,n*4);double t=now();apply(path,opt,a,m,d,w,h);double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("width=%u path=%u pattern=%u R595=%.3f ms R596=%.3f ms speedup=%.3fx\n",w,path,pat,best[0],best[1],best[0]/best[1]);
    }
    printf("PASS %llu exact pixel comparisons\n",checks);free(a);free(b);free(src);free(m);free(d);return 0;
}
