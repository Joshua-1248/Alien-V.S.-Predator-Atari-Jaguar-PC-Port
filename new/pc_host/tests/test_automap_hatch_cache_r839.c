#include "../../jaguar/avp_gpu/automap_hatch_cache_r839.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
static unsigned rng=7;
static unsigned next(void){rng=rng*1664525u+1013904223u;return rng;}
static void check(AvpMapHatchCacheR839 *c,AvpAvpGpuState *s,u8 *maze,u16 w,u16 h,int expected){
    u8 a[4096],b[4096];
    avp_gpu_automap_hatch_completion(s,maze,w,h,a);
    int hit=avp_map_hatch_cached_r839(c,s,maze,w,h,b);
    assert(hit==expected);assert(!memcmp(a,b,sizeof a));
}
int main(void){
    AvpAvpGpuState *s=calloc(1,sizeof *s);AvpMapHatchCacheR839 *c=calloc(1,sizeof *c);u8 *maze=calloc(1,64u*64u*8u);assert(s&&c&&maze);
    unsigned cases=0;
    for(unsigned i=0;i<256u;i++){
        const u16 w=(u16)(1+next()%64),h=(u16)(1+next()%64);
        for(unsigned j=0;j<sizeof s->automap_bits;j++)s->automap_bits[j]=(u8)(next()>>24);
        for(unsigned j=0;j<sizeof s->automap_seen;j++)s->automap_seen[j]=(u8)((next()>>30)&1u);
        for(unsigned j=0;j<64u*64u*8u;j++)maze[j]=(u8)(next()>>24);
        check(c,s,maze,w,h,0);check(c,s,maze,w,h,1);cases+=2;
        s->automap_bits[next()%sizeof s->automap_bits]^=1u;check(c,s,maze,w,h,0);check(c,s,maze,w,h,1);cases+=2;
        s->automap_seen[next()%sizeof s->automap_seen]^=1u;check(c,s,maze,w,h,0);check(c,s,maze,w,h,1);cases+=2;
        maze[next()%((unsigned)w*h*8u)]^=1u;check(c,s,maze,w,h,0);check(c,s,maze,w,h,1);cases+=2;
    }
    memset(c,0,sizeof *c);for(unsigned i=0;i<4u;i++)check(c,s,maze,(u16)(i+1u),64u,0);
    for(unsigned i=0;i<4u;i++)check(c,s,maze,(u16)(i+1u),64u,1);
    cases+=8;
    check(c,s,maze,0,64,0);check(c,s,maze,65,64,0);cases+=2;
    printf("R839 hatch cache: %u exact reference masks (%u cells), input invalidation and four-view reuse PASS\n",cases,cases*4096u);
    free(maze);free(c);free(s);return 0;
}
