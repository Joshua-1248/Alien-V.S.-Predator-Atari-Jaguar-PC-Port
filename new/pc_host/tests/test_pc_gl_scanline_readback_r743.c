#define _POSIX_C_SOURCE 200809L
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../src/pc_gl_scanline_readback_r743.h"
static uint32_t state=0x12345678;
static uint32_t rng(void){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
__attribute__((noinline)) static int old(const uint32_t *a,const uint32_t *b,unsigned w,unsigned h,const AvpPcScanlines *s){
    if(!avp_scanline_active(s))return avp_gl_readback_rgb_equal_r742(a,b,w,h);
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)if(((a[(size_t)(h-1-y)*w+x]^avp_scanline_darken(b[(size_t)y*w+x],avp_scanline_weight(s,x,y)))&0xffffffu)!=0)return 0;
    return 1;
}
__attribute__((noinline)) static int newer(const uint32_t *a,const uint32_t *b,unsigned w,unsigned h,const AvpPcScanlines *s){return avp_gl_readback_scanline_equal_r743(a,b,w,h,s);}
static void fill(uint32_t *a,uint32_t *b,unsigned w,unsigned h,const AvpPcScanlines *s){
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
        uint32_t p=rng();b[(size_t)y*w+x]=p;
        a[(size_t)(h-1-y)*w+x]=(avp_scanline_active(s)?avp_scanline_darken(p,avp_scanline_weight(s,x,y)):p)^0xaa000000u;
    }
}
static void check(unsigned w,unsigned h,AvpPcScanlines s){
    size_t n=(size_t)w*h;uint32_t *aa=malloc((n+1)*4),*bb=malloc((n+1)*4);assert(aa&&bb);uint32_t *a=aa+1,*b=bb+1;
    fill(a,b,w,h,&s);assert(old(a,b,w,h,&s)&&newer(a,b,w,h,&s));
    size_t p=rng()%n;uint32_t bit=1u<<(rng()%24);a[p]^=bit;assert(!old(a,b,w,h,&s)&&!newer(a,b,w,h,&s));a[p]^=bit;
    a[n-1]^=0xff000000;assert(newer(a,b,w,h,&s));free(aa);free(bb);
}
int main(int argc,char **argv){(void)argv;
    if(argc>1){unsigned w=1920,h=1080;size_t n=(size_t)w*h;uint32_t *a=malloc(n*4),*b=malloc(n*4);assert(a&&b);
      for(unsigned style=0;style<12;style++){
        AvpPcScanlines s={1,style,3,4,55,2};fill(a,b,w,h,&s);
        double vals[2][3]; for(unsigned k=0;k<3;k++)for(unsigned j=0;j<2;j++){unsigned which=(j+k)%2;double t=now();for(unsigned l=0;l<12;l++)assert((which?newer:old)(a,b,w,h,&s));vals[which][k]=(now()-t)*1000/12;}
        for(unsigned j=0;j<2;j++)for(unsigned k=0;k<3;k++)for(unsigned l=k+1;l<3;l++)if(vals[j][l]<vals[j][k]){double t=vals[j][l];vals[j][l]=vals[j][k];vals[j][k]=t;}
        printf("style %u old %.3f ms new %.3f ms\n",style,vals[0][1],vals[1][1]);fflush(stdout);
      }free(a);free(b);return 0;}
    unsigned count=0;
    for(unsigned style=0;style<12;style++)for(unsigned t=1;t<=16;t++)for(unsigned sp=1;sp<=16;sp++){
       AvpPcScanlines s={1,style,t,sp,1+rng()%100,rng()%32};check(65+rng()%83,64+rng()%15,s);count++;
    }
    for(unsigned i=0;i<2000;i++){AvpPcScanlines s={1,rng()%14,1+rng()%17,1+rng()%17,rng()%102,rng()%34};check(1+rng()%137,1+rng()%99,s);count++;}
    for(unsigned i=0;i<12;i++){AvpPcScanlines s={1,i,16,16,100,31};check(1920,1080,s);count++;}
    printf("PASS %u differential cases (valid RGB, RGB mismatch, alpha-only change)\n",count);return 0;
}
