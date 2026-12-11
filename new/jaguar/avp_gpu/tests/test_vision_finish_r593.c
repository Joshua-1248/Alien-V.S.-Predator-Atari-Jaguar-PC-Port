#define _POSIX_C_SOURCE 200809L
#include "../vision_coverage_r537.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint32_t seed=593;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void fill(uint32_t *s,uint32_t *b,uint32_t *h,size_t n,unsigned p){
    for(size_t i=0;i<n;i++){
        uint32_t r=rnd(),q=rnd();
        int hit=p==0?0:p==1?1:p==2?(r>>31)!=0:p==3?((i/128u)&1u)!=0:p==4?(r&255u)<3u:i%1024u==0;
        s[i]=(r&0xffffffu)|((hit?q%255u:255u)<<24);b[i]=rnd();h[i]=rnd();
    }
}
__attribute__((noinline)) static void base(uint32_t *s,uint32_t *b,uint32_t *h,size_t n,int a){
    if(b&&!h&&!a)avp_vision_coverage_finish(s,b,NULL,n,0);
    else if(a)avp_vision_coverage_finish(s,b,h,n,1);
    else avp_vision_coverage_finish(s,b,h,n,0);
}
__attribute__((noinline)) static void opt(uint32_t *s,uint32_t *b,uint32_t *h,size_t n,int a){avp_vision_coverage_finish_r593(s,b,h,n,a);}
int main(void){
    const size_t n=2560u*1440u,bytes=(n+16)*4;
    uint32_t *s=malloc(bytes),*b=malloc(bytes),*h=malloc(bytes),*x=malloc(bytes),*y=malloc(bytes),*z=malloc(bytes),*u=malloc(bytes),*v=malloc(bytes),*w=malloc(bytes);assert(s&&b&&h&&x&&y&&z&&u&&v&&w);
    const size_t sizes[]={0,1,2,3,4,5,7,8,9,15,16,17,63,64,65,319,320,321,4095,4096,4097,320u*228,853u*607,1920u*1080,n};
    unsigned long long checks=0;
    for(unsigned d=0;d<sizeof sizes/sizeof sizes[0];d++)for(unsigned p=0;p<6;p++)for(unsigned mode=0;mode<8;mode++){
        size_t len=sizes[d]+8,sz=len*4,off=(d+p+mode)%4;
        fill(s,b,h,len,p);memcpy(x,s,sz);memcpy(y,b,sz);memcpy(z,h,sz);memcpy(u,s,sz);memcpy(v,b,sz);memcpy(w,h,sz);
        base(x+off,mode&1?y+off:NULL,mode&2?z+off:NULL,sizes[d],mode&4);
        opt(u+off,mode&1?v+off:NULL,mode&2?w+off:NULL,sizes[d],mode&4);
        assert(!memcmp(x,u,sz)&&!memcmp(y,v,sz)&&!memcmp(z,w,sz));checks+=sizes[d];
    }
    for(unsigned pat=0;pat<256;pat++)for(unsigned tag=0;tag<256;tag++)for(unsigned mode=0;mode<8;mode++){
        for(unsigned i=0;i<8;i++){s[i]=(rnd()&0xffffffu)|(((pat>>i)&1u?tag:255u)<<24);b[i]=rnd();h[i]=rnd();}
        memcpy(x,s,32);memcpy(y,b,32);memcpy(z,h,32);memcpy(u,s,32);memcpy(v,b,32);memcpy(w,h,32);
        base(x,mode&1?y:NULL,mode&2?z:NULL,8,mode&4);opt(u,mode&1?v:NULL,mode&2?w:NULL,8,mode&4);
        assert(!memcmp(x,u,32)&&!memcmp(y,v,32)&&!memcmp(z,w,32));checks+=8;
    }
    printf("PASS %llu exact pixel triplets including guards\n",checks);
    if(!getenv("NO_BENCH"))for(unsigned mode=0;mode<8;mode++)if(mode==5||mode==6||mode==7)for(unsigned p=0;p<6;p++){
        fill(s,b,h,n,p);double best[2]={1e9,1e9};
        for(unsigned j=0;j<8;j++)for(unsigned k=0;k<2;k++){
            unsigned fast=(j+k)&1;memcpy(x,s,n*4);memcpy(y,b,n*4);memcpy(z,h,n*4);double t=now();
            if(fast)opt(x,mode&1?y:NULL,mode&2?z:NULL,n,mode&4);else base(x,mode&1?y:NULL,mode&2?z:NULL,n,mode&4);
            double ms=(now()-t)*1000;if(j&&ms<best[fast])best[fast]=ms;
        }
        printf("mode=%u pattern=%u R592=%.3f ms R593=%.3f ms speedup=%.3fx\n",mode,p,best[0],best[1],best[0]/best[1]);
    }
    free(s);free(b);free(h);free(x);free(y);free(z);free(u);free(v);free(w);return 0;
}
