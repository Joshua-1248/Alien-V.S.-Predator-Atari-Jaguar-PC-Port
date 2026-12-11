#define _POSIX_C_SOURCE 200809L
#include "pc/pc_vignette.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
void r614_apply(AvpPcVignetteMask *,uint32_t *,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,unsigned,int);
void r614_destroy(AvpPcVignetteMask *);
static uint32_t rng=0x615d1234u;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static unsigned dispatched;
static void reverse_rows(AvpVignetteRowsFn fn,void *ctx,unsigned rows,unsigned pixels){
    (void)pixels;dispatched++;
    for(unsigned i=7;i>0;i--)fn(ctx,(uint64_t)rows*(i-1)/7,(uint64_t)rows*i/7);
}
static void actual_rows(AvpVignetteRowsFn fn,void *ctx,unsigned rows,unsigned pixels){
    dispatched++;avp_vignette_dispatch_r615(fn,ctx,rows,pixels);
}
int main(void){
    const unsigned dims[][2]={{319,229},{1919,1080},{1920,1080},{2560,1440},{2561,1441},{3440,1440},{3840,2160}};
    const unsigned strengths[]={0,1,5,25,50,67,95,100,101,50};
    uint64_t checks=0;AvpPcVignetteMask old={0},cur={0};
    for(unsigned d=0;d<sizeof dims/sizeof *dims;d++){
        unsigned w=dims[d][0],h=dims[d][1],p=w+19,fh=h+6,x=5,y=3;size_t n=(size_t)p*fh;
        uint32_t *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4);assert(src&&a&&b);
        for(size_t i=0;i<n;i++)src[i]=rnd();
        for(unsigned i=0;i<sizeof strengths/sizeof *strengths;i++){
            unsigned s=strengths[i];memcpy(a,src,n*4);memcpy(b,src,n*4);
            r614_apply(&old,a,p,p-1,fh,x,y,w,h,s,1);
            unsigned before=dispatched;
            avp_pc_vignette_apply_dispatch_r615(&cur,b,p,p-1,fh,x,y,w,h,s,actual_rows);
            assert(dispatched-before==(unsigned)(w>=1920&&h>=1080&&s>0&&s<=100));
            assert(!memcmp(a,b,n*4));checks+=(uint64_t)w*h;
            memcpy(b,src,n*4);avp_pc_vignette_apply_dispatch_r615(&cur,b,p,p-1,fh,x,y,w,h,s,reverse_rows);
            assert(!memcmp(a,b,n*4));checks+=(uint64_t)w*h;
            memcpy(b,src,n*4);avp_pc_vignette_apply_micro(&cur,b,p,p-1,fh,x,y,w,h,s,1);
            assert(!memcmp(a,b,n*4));checks+=(uint64_t)w*h;
            if(!getenv("NO_BENCH")&&d>=2&&(s==1||s==25||s==50||s==100)){
                double best[2]={1e9,1e9};
                for(unsigned rep=0;rep<8;rep++)for(unsigned t=0;t<2;t++){
                    unsigned opt=(rep+t)%2;memcpy(b,src,n*4);double start=now();
                    if(opt)avp_pc_vignette_apply_dispatch_r615(&cur,b,p,p-1,fh,x,y,w,h,s,avp_vignette_dispatch_r615);
                    else r614_apply(&old,b,p,p-1,fh,x,y,w,h,s,1);
                    double ms=(now()-start)*1000;if(rep>=2&&ms<best[opt])best[opt]=ms;
                    assert(!memcmp(a,b,n*4));
                }
                printf("%ux%u strength=%u R614=%.3f R615=%.3f speedup=%.3fx\n",w,h,s,best[0],best[1],best[0]/best[1]);fflush(stdout);
            }
        }
        free(cur.left_count);free(cur.right_count);cur.left_count=cur.right_count=NULL;cur.span_valid=0;
        memcpy(a,src,n*4);memcpy(b,src,n*4);r614_apply(&old,a,p,p-1,fh,x,y,w,h,67,1);
        unsigned before=dispatched;avp_pc_vignette_apply_dispatch_r615(&cur,b,p,p-1,fh,x,y,w,h,67,actual_rows);
        assert(dispatched==before&&!memcmp(a,b,n*4));checks+=(uint64_t)w*h;
        memcpy(b,src,n*4);avp_pc_vignette_apply_dispatch_r615(&cur,b,p,p+1,fh,x,y,w,h,67,actual_rows);
        avp_pc_vignette_apply_dispatch_r615(&cur,b,p,p-1,fh,x,fh,w,h,67,actual_rows);
        assert(dispatched==before&&!memcmp(b,src,n*4));free(src);free(a);free(b);
    }
    r614_destroy(&old);avp_pc_vignette_destroy(&cur);
    printf("PASS %llu exact pixel comparisons plus padding, invalid settings, fallback, resize and reverse partitions\n",(unsigned long long)checks);return 0;
}
