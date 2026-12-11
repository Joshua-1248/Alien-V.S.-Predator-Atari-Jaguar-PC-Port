#include "../static_world_reuse_r527.h"
#include <assert.h>
#include <stdio.h>
/* Use intentionally non-invertible RGB/CRY pairs and mixed provenance. */
int main(void){
    AvpStaticWorldReuse *c=calloc(1,sizeof(*c));assert(c);
    unsigned char maze[32768]={0};
    const unsigned sizes[][2]={{1280,720},{1920,1080},{2560,1440},{1281,721}};
    size_t checks=0;
    for(unsigned j=0;j<4;j++){
        AvpStaticWorldKey k={sizes[j][0],sizes[j][1],64,64,1,2,3,1,0,0,0,0,0};
        size_t n=(size_t)k.width*k.height,b=(n+7u)/8u;
        uint32_t *rgb=malloc(n*4),*out=malloc(n*4);
        uint16_t *words=malloc(n*2),*wout=malloc(n*2);
        unsigned char *valid=malloc(b),*vout=malloc(b);
        assert(rgb&&out&&words&&wout&&valid&&vout);
        for(size_t i=0;i<n;i++){rgb[i]=(uint32_t)(i/2u)&0xffffff;words[i]=(uint16_t)(i*40503u);}
        for(size_t i=0;i<b;i++)valid[i]=(unsigned char)(i*131u);
        assert(avp_static_world_observe_mode(c,&k,maze,sizeof maze,1)==AVP_WORLD_MISS);
        assert(avp_static_world_observe_mode(c,&k,maze,sizeof maze,1)==AVP_WORLD_SAVE);
        assert(!avp_static_world_save(c,rgb,n));
        assert(!avp_static_world_save_planes(c,rgb,n,words,NULL));
        assert(avp_static_world_save_planes(c,rgb,n,words,valid));
        for(unsigned t=0;t<3;t++){
            memset(out,0xff,n*4);memset(wout,0xff,n*2);memset(vout,0xff,b);
            assert(avp_static_world_observe_mode(c,&k,maze,sizeof maze,1)==AVP_WORLD_REUSE);
            assert(!avp_static_world_restore(c,out,n,wout,NULL));
            assert(!avp_static_world_restore(c,out,n,NULL,NULL));
            assert(!avp_static_world_restore(c,out,n-1,wout,vout));
            assert(out[0]==UINT32_MAX&&wout[0]==UINT16_MAX&&vout[0]==255);
            assert(avp_static_world_restore(c,out,n,wout,vout));
            assert(!memcmp(rgb,out,n*4)&&!memcmp(words,wout,n*2)&&!memcmp(valid,vout,b));
            checks+=n;
            /* Simulate subsequent actor/weapon/HUD overwrites. */
            memset(out,0,n*4);memset(wout,0,n*2);memset(vout,0,b);
        }
        assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_MISS);
        assert(!avp_static_world_restore(c,out,n,NULL,NULL));
        assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_SAVE);
        assert(avp_static_world_save(c,rgb,n));
        assert(avp_static_world_restore(c,out,n,NULL,NULL));assert(!memcmp(rgb,out,n*4));
        assert(!avp_static_world_restore(c,out,n,wout,vout));
        assert(avp_static_world_observe_mode(c,&k,maze,sizeof maze,1)==AVP_WORLD_MISS);
        assert(avp_static_world_observe_mode(c,&k,maze,sizeof maze,1)==AVP_WORLD_SAVE);
        assert(avp_static_world_save_planes(c,rgb,n,words,valid));
        maze[6]^=1;
        assert(avp_static_world_observe_mode(c,&k,maze,sizeof maze,1)==AVP_WORLD_MISS);
        assert(!avp_static_world_restore(c,out,n,wout,vout));
        avp_static_world_invalidate(c);assert(!avp_static_world_restore(c,out,n,wout,vout));
        free(rgb);free(out);free(words);free(wout);free(valid);free(vout);
    }
    avp_static_world_destroy(c);
    printf("PASS: %zu restored pixels, RGB/CRY/valid exact, layer overwrites, mode switches, resize, odd dimensions, missing planes, door changes and invalidation\n",checks);
}
