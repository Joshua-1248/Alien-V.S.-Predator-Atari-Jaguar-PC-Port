/* Independently authored R739 differential test; compare with unchanged R738.
 * The audit reproduction script compiles the archived baseline under a renamed symbol. */
#define _POSIX_C_SOURCE 200809L
#include "pc/pc_hybrid_overlay.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
int avp_overlay_r738_finish(AvpHybridOverlay *,const uint32_t *,uint32_t,uint32_t);
static uint32_t rng=0x729c4a12u;
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static unsigned cases;
static void same(const AvpHybridOverlay *a,const AvpHybridOverlay *b,int x,int y){
    assert(x==y&&a->valid==b->valid&&a->changed==b->changed&&a->transparent==b->transparent);
    assert(a->min_x==b->min_x&&a->max_x==b->max_x&&a->min_y==b->min_y&&a->max_y==b->max_y);
    assert(!memcmp(a->foreground,b->foreground,(size_t)a->width*a->height*4u));cases++;
}
static void check(unsigned w,unsigned h,unsigned pad,unsigned pattern){
    AvpHybridOverlay a={0},b={0};assert(avp_hybrid_overlay_ensure(&a,w,h)&&avp_hybrid_overlay_ensure(&b,w,h));
    unsigned stride=w+pad;uint32_t *base=malloc(((size_t)stride*h+1u)*4u);assert(base);uint32_t *p=base+1;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<stride;x++){
        uint32_t v=next();p[(size_t)y*stride+x]=v;
        if(x<w){unsigned changed=pattern<16u ? (pattern>>(x%4u))&1u : pattern==117u ? (y==h/4u||y==h/2u||y==3u*h/4u) && (x==0u||x==w-1u) : (next()%101u<pattern-16u);
            a.world[(size_t)y*w+x]=b.world[(size_t)y*w+x]=v^0xab000000u^(changed?0x4100u:0u);}
    }
    const unsigned caps[]={0,1,25,50,75,99,100};
    for(unsigned i=0;i<sizeof(caps)/sizeof(caps[0]);i++){
        int r=avp_overlay_r738_finish(&a,p,stride,caps[i]);
        assert(!setenv("AVP_HYBRID_SOURCE_THREADS","4",1));same(&a,&b,r,avp_hybrid_overlay_finish(&b,p,stride,caps[i]));
        assert(!setenv("AVP_HYBRID_SOURCE_THREADS","1",1));same(&a,&b,r,avp_hybrid_overlay_finish(&b,p,stride,caps[i]));
    }
    assert(!unsetenv("AVP_HYBRID_SOURCE_THREADS"));same(&a,&b,avp_overlay_r738_finish(&a,p,stride,75),avp_hybrid_overlay_finish(&b,p,stride,75));
    free(base);avp_hybrid_overlay_destroy(&a);avp_hybrid_overlay_destroy(&b);
}
static void alias_test(void){
    AvpHybridOverlay a={0},b={0};assert(avp_hybrid_overlay_ensure(&a,35,9)&&avp_hybrid_overlay_ensure(&b,35,9));
    for(unsigned i=0;i<315u;i++){a.world[i]=b.world[i]=next();a.foreground[i]=b.foreground[i]=next();}
    assert(!setenv("AVP_HYBRID_SOURCE_THREADS","4",1));same(&a,&b,avp_overlay_r738_finish(&a,a.foreground,35,75),avp_hybrid_overlay_finish(&b,b.foreground,35,75));
    avp_hybrid_overlay_destroy(&a);avp_hybrid_overlay_destroy(&b);
}
static double now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return t.tv_sec+t.tv_nsec*1e-9;}
static void bench(unsigned w,unsigned h,unsigned density,const char *threads){
    AvpHybridOverlay a={0},b={0};assert(avp_hybrid_overlay_ensure(&a,w,h)&&avp_hybrid_overlay_ensure(&b,w,h));
    size_t n=(size_t)w*h;uint32_t *p=malloc(n*4u);assert(p);
    for(size_t i=0;i<n;i++){p[i]=next();a.world[i]=b.world[i]=p[i]^((next()%100u<density)?1u:0u);}
    assert(!setenv("AVP_HYBRID_SOURCE_THREADS",threads,1));
    same(&a,&b,avp_overlay_r738_finish(&a,p,w,100),avp_hybrid_overlay_finish(&b,p,w,100));
    double times[2][5];unsigned reps=24;
    for(unsigned k=0;k<5;k++)for(unsigned j=0;j<2;j++){
        unsigned mode=(k+j)&1u;double t=now();
        for(unsigned i=0;i<reps;i++){assert(mode?avp_hybrid_overlay_finish(&b,p,w,100):avp_overlay_r738_finish(&a,p,w,100));}
        times[mode][k]=(now()-t)*1000.0/reps;
    }
    for(unsigned m=0;m<2;m++)for(unsigned i=0;i<5;i++)for(unsigned j=i+1;j<5;j++)if(times[m][i]>times[m][j]){double t=times[m][i];times[m][i]=times[m][j];times[m][j]=t;}
    printf("%ux%u threads=%s density=%u%% median ms R738=%0.4f R739=%0.4f reduction=%0.2f%%\n",w,h,threads,density,times[0][2],times[1][2],100.0*(1-times[1][2]/times[0][2]));
    free(p);avp_hybrid_overlay_destroy(&a);avp_hybrid_overlay_destroy(&b);
}
static void exhaustive_masks(void){
    AvpHybridOverlay a={0},b={0};assert(avp_hybrid_overlay_ensure(&a,19,1)&&avp_hybrid_overlay_ensure(&b,19,1));
    uint32_t p[22];for(unsigned x=0;x<22;x++)p[x]=next();
    assert(!setenv("AVP_HYBRID_SOURCE_THREADS","1",1));
    for(unsigned mask=0;mask<65536u;mask++){
        for(unsigned x=0;x<19;x++)a.world[x]=b.world[x]=p[x]^0x55000000u^((x<16u?(mask>>x)&1u:x==18u&&(mask&1u))?1u:0u);
        unsigned cap=mask%101u;
        same(&a,&b,avp_overlay_r738_finish(&a,p,22,cap),avp_hybrid_overlay_finish(&b,p,22,cap));
    }
    avp_hybrid_overlay_destroy(&a);avp_hybrid_overlay_destroy(&b);
}
int main(int argc,char **argv){
    if(argc>1&&strcmp(argv[1],"bench")==0){for(unsigned d=0;d<=100;d+=25){bench(1920,1080,d,"1");bench(1920,1080,d,"4");}return 0;}
    for(unsigned w=1;w<=19;w++)for(unsigned p=0;p<16;p++)check(w,4u+p%7u,p%5u,p);
    for(unsigned i=0;i<70;i++)check(1u+next()%257u,1u+next()%83u,next()%9u,16u+next()%102u);
    check(1024,1024,3,117);check(1921,1081,1,41);check(2560,1440,0,66);check(4096,257,0,116);
    exhaustive_masks();alias_test();printf("PASS: %u exact differential cases, serial/parallel/auto, alias, bounds, caps and pixels.\n",cases);return 0;
}
