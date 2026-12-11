#include "../static_world_reuse_r527.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    AvpStaticWorldReuse *c=calloc(1,sizeof(*c));
    unsigned char maze[32768]={0};
    AvpStaticWorldKey k={1280,720,64,64,0x18000,0x28000,0,1,1,1,0,0,0};
    size_t n=(size_t)k.width*k.height;
    uint32_t *p=malloc(n*sizeof(*p));assert(c&&p);
    for(size_t i=0;i<n;i++)p[i]=(uint32_t)(i*2654435761u);
    assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_MISS);
    assert(!c->pixels);
    assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_SAVE);
    assert(avp_static_world_save(c,p,n));
    assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_REUSE);
    assert(!memcmp(p,c->pixels,n*sizeof(*p)));
    /* Every key field independently invalidates; no padding dependency. */
    for(unsigned f=0;f<13;f++){
        AvpStaticWorldKey q=k;uint32_t fields[13];memcpy(fields,&q,sizeof fields);fields[f]^=1;memcpy(&q,fields,sizeof q);
        assert(avp_static_world_observe(c,&q,maze,sizeof maze)==AVP_WORLD_MISS);
        assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_MISS);
        assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_SAVE);
        assert(avp_static_world_save(c,p,n));
    }
    /* Every byte position, including both door bytes and all maze edges. */
    for(size_t i=0;i<sizeof maze;i++){
        maze[i]^=1;
        assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_MISS);
        assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_SAVE);
        /* Avoid copying nearly 4 MB each iteration; re-arm validity only
         * after checking the invalidation, with an existing exact snapshot. */
        c->valid=1;
        assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_REUSE);
    }
    avp_static_world_invalidate(c);assert(!c->valid&&!c->observed);
    assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_MISS);
    assert(avp_static_world_observe(c,&k,maze,sizeof maze-1)==AVP_WORLD_MISS);
    assert(!avp_static_world_save(c,p,n));
    assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_MISS);
    assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_SAVE);
    assert(!avp_static_world_save(c,p,n-1));assert(!c->valid);
    assert(avp_static_world_save(c,p,n));
    avp_static_world_destroy(c);free(p);
    puts("PASS: 13 key fields, 32768 maze-byte invalidations, exact color copy, delayed allocation, invalid length and explicit invalidation");return 0;
}
