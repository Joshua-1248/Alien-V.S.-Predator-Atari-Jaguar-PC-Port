#define _POSIX_C_SOURCE 200809L
#include "../static_world_reuse_r527.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
static double ms(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return t.tv_sec*1000.0+t.tv_nsec/1e6;}
int main(void){
    unsigned char maze[64*64*8]={0};
    AvpStaticWorldReuse *c=calloc(1,sizeof(*c));assert(c);
    size_t checked=0;
    const unsigned sizes[][2]={{1280,720},{1281,721},{1920,1080},{2560,1440}};
    for(unsigned t=0;t<4;t++){
        AvpStaticWorldKey k={sizes[t][0],sizes[t][1],64,64,1,2,3,1,0,0,0,0,0};
        const size_t n=(size_t)k.width*k.height;
        uint32_t *p=calloc(n,4),*q=malloc(n*4);assert(p&&q);
        assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_MISS);
        assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_SAVE);
        assert(avp_static_world_save(c,p,n)&&c->rgb_black);
        for(unsigned i=0;i<8;i++){
            memset(q,0xa5,n*4);assert(avp_static_world_restore(c,q,n,NULL,NULL));
            assert(!memcmp(p,q,n*4));checked+=n;
        }
        for(unsigned j=0;j<3;j++){
            p[j==0?0:j==1?n/2:n-1]=j==1?0xff000000u:1;
            assert(avp_static_world_save(c,p,n)&&!c->rgb_black);
            assert(avp_static_world_restore(c,q,n,NULL,NULL));assert(!memcmp(p,q,n*4));checked+=n;
            memset(p,0,n*4);
        }
        assert(avp_static_world_save(c,p,n)&&c->rgb_black);
        maze[7]^=1;assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_MISS);
        assert(!avp_static_world_restore(c,q,n,NULL,NULL));
        assert(avp_static_world_observe(c,&k,maze,sizeof maze)==AVP_WORLD_SAVE);
        assert(avp_static_world_save(c,p,n));
        if(t==3){
            double a=ms();for(unsigned i=0;i<300;i++){memcpy(q,p,n*4);__asm__ volatile("" : : "g"(q) : "memory");}double b=ms();
            for(unsigned i=0;i<300;i++){assert(avp_static_world_restore(c,q,n,NULL,NULL));__asm__ volatile("" : : "g"(q) : "memory");}double d=ms();
            printf("1440p isolated black restore: copy %.3f ms/frame, zero %.3f ms/frame\n",(b-a)/300,(d-b)/300);
        }
        free(p);free(q);
    }
    avp_static_world_destroy(c);printf("PASS %zu exact black/nonblack restore pixels, stale key and high-byte tests\n",checked);return 0;
}
