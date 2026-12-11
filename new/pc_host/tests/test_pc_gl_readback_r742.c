#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../src/pc_gl_readback_r742.h"
static uint32_t seed=0x7421994u;
static uint32_t next(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
#if defined(__GNUC__)
__attribute__((noinline))
#endif
static int old(const uint32_t *rb,const uint32_t *exp,unsigned w,unsigned h){
    for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++)
        if((rb[(size_t)(h-1u-j)*w+i]&0xffffffu)!=(exp[(size_t)j*w+i]&0xffffffu))return 0;
    return 1;
}
#if defined(__GNUC__)
__attribute__((noinline))
#endif
static int fast(const uint32_t *rb,const uint32_t *exp,unsigned w,unsigned h){return avp_gl_readback_rgb_equal_r742(rb,exp,w,h);}
static void fill(uint32_t *a,uint32_t *b,unsigned w,unsigned h){for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
    uint32_t v=next();a[(size_t)(h-1-y)*w+x]=v;b[(size_t)y*w+x]=(v&0xffffffu)|(next()&0xff000000u);
}}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(int argc,char **argv){(void)argv;
    if(argc==1){unsigned checks=0;for(unsigned z=0;z<5000;z++){
        unsigned w=1+next()%135,h=1+next()%39;size_t n=(size_t)w*h;unsigned ao=next()%4,bo=next()%4;
        uint32_t *aa=malloc((n+ao)*4),*bb=malloc((n+bo)*4);assert(aa&&bb);uint32_t *a=aa+ao,*b=bb+bo;fill(a,b,w,h);
        assert(old(a,b,w,h)&&fast(a,b,w,h));checks++;
        size_t i=next()%n;a[i]^=1u<<(next()%24);assert(!old(a,b,w,h)&&!fast(a,b,w,h));checks++;
        fill(a,b,w,h);a[n-1]^=0x80000000u;assert(old(a,b,w,h)&&fast(a,b,w,h));checks++;free(aa);free(bb);
    }printf("PASS %u exact bottom-up RGB readback cases\n",checks);return 0;}
    unsigned dims[][2]={{608,456},{1920,1080},{2560,1440}};volatile int sink=0;
    int (*volatile fns[])(const uint32_t*,const uint32_t*,unsigned,unsigned)={old,fast};
    for(unsigned k=0;k<3;k++){unsigned w=dims[k][0],h=dims[k][1];size_t n=(size_t)w*h;uint32_t *a=malloc(n*4),*b=malloc(n*4);assert(a&&b);fill(a,b,w,h);
        for(unsigned r=0;r<6;r++){unsigned mode=r&1;double t=now();for(unsigned i=0;i<100;i++)sink+=fns[mode](a,b,w,h);printf("%ux%u %s %.3f ms/call\n",w,h,mode?"R742":"R741",(now()-t)*10);}
        free(a);free(b);
    }assert(sink==1800);return 0;}
