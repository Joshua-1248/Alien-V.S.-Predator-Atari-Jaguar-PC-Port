#include "../static_world_reuse_r527.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    const AvpStaticWorldKey k={1280,720,64,64,1,2,3,6,0,0,0,0,0};
    AvpStaticWorldKey moving=k;
    unsigned char maze[64*64*8]={0};
    const size_t n=(size_t)k.width*k.height;
    AvpStaticWorldReuse *c=calloc(1,sizeof(*c));
    uint32_t *p=calloc(n,4),*q=malloc(n*4);assert(c&&p&&q);
    avp_static_world_set_black_only_filter(c,1);
    assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_MISS);
    assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_SAVE);
    assert(avp_static_world_save(c,p,n)&&c->rgb_black&&!c->pixels);
    assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_REUSE);
    memset(q,0xff,n*4);assert(avp_static_world_restore(c,q,n,NULL,NULL));assert(!memcmp(p,q,n*4));
    moving.angle++;
    assert(avp_static_world_observe(c,&moving,maze,sizeof maze)==AVP_WORLD_MISS);
    assert(!avp_static_world_restore(c,q,n,NULL,NULL));
    assert(avp_static_world_observe(c,&moving,maze,sizeof maze)==AVP_WORLD_SAVE);
    p[n-1]=1;assert(!avp_static_world_save(c,p,n)&&!c->valid&&c->black_rejected);
    assert(avp_static_world_observe(c,&moving,maze,sizeof maze)==AVP_WORLD_MISS);
    maze[6]=1;assert(avp_static_world_observe(c,&moving,maze,sizeof maze)==AVP_WORLD_MISS);
    assert(avp_static_world_observe(c,&moving,maze,sizeof maze)==AVP_WORLD_SAVE);
    p[n-1]=0;assert(avp_static_world_save(c,p,n)&&c->rgb_black);
    avp_static_world_set_black_only_filter(c,0);
    assert(!avp_static_world_restore(c,q,n,NULL,NULL));
    assert(avp_static_world_observe(c,&moving,maze,sizeof maze)==AVP_WORLD_MISS);
    assert(avp_static_world_observe(c,&moving,maze,sizeof maze)==AVP_WORLD_SAVE);
    p[0]=0x123456;assert(avp_static_world_save(c,p,n)&&!c->rgb_black);
    assert(avp_static_world_restore(c,q,n,NULL,NULL)&&!memcmp(p,q,n*4));
    avp_static_world_set_black_only_filter(c,1);
    assert(!avp_static_world_restore(c,q,n,NULL,NULL));
    free(p);free(q);avp_static_world_destroy(c);puts("PASS exact black filtered restore, nonblack rejection, motion, geometry and filter changes");
}
