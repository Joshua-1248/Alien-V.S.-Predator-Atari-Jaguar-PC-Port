/* Independently authored differential foreground extraction test. Link R706
 * pc_hybrid_overlay.c with -Davp_hybrid_overlay_finish=avp_overlay_r706_finish,
 * and rename its other public entry points (see R707 audit script). */
#define _POSIX_C_SOURCE 200809L
#include "pc/pc_hybrid_overlay.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
int avp_overlay_r706_finish(AvpHybridOverlay *,const uint32_t *,uint32_t,uint32_t);
static uint32_t rng=0x579ca13bu;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static unsigned tests;
static void compare(AvpHybridOverlay *a,AvpHybridOverlay *b,const uint32_t *p,unsigned stride,unsigned cap){
    int x=avp_overlay_r706_finish(a,p,stride,cap),y=avp_hybrid_overlay_finish(b,p,stride,cap);
    assert(x==y&&a->valid==b->valid&&a->changed==b->changed&&a->transparent==b->transparent);
    assert(a->min_x==b->min_x&&a->max_x==b->max_x&&a->min_y==b->min_y&&a->max_y==b->max_y);
    assert(memcmp(a->foreground,b->foreground,(size_t)a->width*a->height*4u)==0);tests++;
}
static void check(unsigned w,unsigned h,unsigned pad,unsigned pattern){
    AvpHybridOverlay a={0},b={0};assert(avp_hybrid_overlay_ensure(&a,w,h)&&avp_hybrid_overlay_ensure(&b,w,h));
    unsigned stride=w+pad;uint32_t *base=malloc(((size_t)stride*h+1)*4u);assert(base);uint32_t *p=base+1;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<stride;x++){
        uint32_t v=next();p[(size_t)y*stride+x]=v;
        if(x<w){uint32_t c=v^0xab000000u;
            if(pattern<16u ? ((pattern>>(x%4u))&1u) : (next()%101u<pattern-16u))c^=0x00004100u;
            a.world[(size_t)y*w+x]=b.world[(size_t)y*w+x]=c;
        }
    }
    const unsigned caps[]={0,1,25,50,75,99,100};
    for(unsigned i=0;i<sizeof(caps)/sizeof(caps[0]);i++)compare(&a,&b,p,stride,caps[i]);
    free(base);avp_hybrid_overlay_destroy(&a);avp_hybrid_overlay_destroy(&b);
}
static double now(void){struct timespec t;assert(clock_gettime(CLOCK_MONOTONIC,&t)==0);return t.tv_sec+t.tv_nsec*1e-9;}
static void bench(unsigned w,unsigned h,unsigned density){
    AvpHybridOverlay a={0},b={0};assert(avp_hybrid_overlay_ensure(&a,w,h)&&avp_hybrid_overlay_ensure(&b,w,h));
    size_t n=(size_t)w*h;uint32_t *p=malloc(n*4u);assert(p);
    for(size_t i=0;i<n;i++){p[i]=next();a.world[i]=b.world[i]=p[i]^((next()%100u<density)?1u:0u);}
    compare(&a,&b,p,w,100);double old[5],cur[5];unsigned reps=w*h>1000000u?80:240;
    for(unsigned k=0;k<5;k++){
        for(unsigned j=0;j<2;j++){
            unsigned sel=(k+j)&1u;double t=now();
            for(unsigned i=0;i<reps;i++)assert(sel?avp_hybrid_overlay_finish(&b,p,w,100):avp_overlay_r706_finish(&a,p,w,100));
            (sel?cur:old)[k]=(now()-t)*1000.0/reps;
        }
    }
    for(unsigned i=0;i<5;i++)for(unsigned j=i+1;j<5;j++){if(old[i]>old[j]){double t=old[i];old[i]=old[j];old[j]=t;}if(cur[i]>cur[j]){double t=cur[i];cur[i]=cur[j];cur[j]=t;}}
    printf("%ux%u density=%u%% median ms R706=%.6f R707=%.6f reduction=%.2f%%\n",w,h,density,old[2],cur[2],100.0*(1-cur[2]/old[2]));
    free(p);avp_hybrid_overlay_destroy(&a);avp_hybrid_overlay_destroy(&b);
}
int main(int argc,char **argv){
    for(unsigned w=1;w<=35;w++)for(unsigned h=1;h<=5;h++)for(unsigned p=0;p<16;p++)check(w,h,p%5u,p);
    for(unsigned i=0;i<150;i++)check(1+next()%257u,1+next()%83u,next()%9u,16u+next()%101u);
    printf("PASS: %u differential cases, exact pixels/counts/bounds/coverage, padded and unaligned rows.\n",tests);
    if(argc>1&&strcmp(argv[1],"--bench")==0){for(unsigned d=0;d<=100;d+=25){bench(320,228,d);bench(1920,1080,d);}}
    return 0;
}
