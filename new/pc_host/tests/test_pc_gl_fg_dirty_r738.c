/* Exact differential and isolated timing; no game FPS claim. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../src/pc_gl_fg_dirty_r738.h"
typedef struct {unsigned x0,y0,x1,y1;} Box;
static uint32_t seed=0x19493738u;
static uint32_t rng(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static __attribute__((noinline)) Box reference(const uint32_t *old,const uint32_t *src,unsigned w,unsigned h,unsigned stride){
    Box b={w,h,0,0};
    for(unsigned j=0;j<h;j++){
        const uint32_t *a=old+(size_t)j*w,*s=src+(size_t)j*stride;
        if(!memcmp(a,s,(size_t)w*4u))continue;
        unsigned lo=0,hi=w;
        while(lo<w&&a[lo]==s[lo])lo++;
        while(hi>lo&&a[hi-1u]==s[hi-1u])hi--;
        if(lo<b.x0)b.x0=lo;
        if(hi>b.x1)b.x1=hi;
        if(j<b.y0)b.y0=j;
        b.y1=j+1u;
    }return b;
}
static __attribute__((noinline)) Box selected(const uint32_t *a,const uint32_t *s,unsigned w,unsigned h,unsigned stride){Box b;avp_gl_fg_dirty_r738(a,s,w,h,stride,&b.x0,&b.y0,&b.x1,&b.y1);return b;}
static void equal(Box a,Box b){assert(a.x0==b.x0&&a.y0==b.y0&&a.x1==b.x1&&a.y1==b.y1);}
static double now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return t.tv_sec+t.tv_nsec*1e-9;}
static volatile unsigned sink;
int main(void){
    unsigned cases=0;
    for(unsigned w=1;w<=129;w++)for(unsigned h=1;h<=9;h++){
        unsigned stride=w+7;
        uint32_t *a=malloc((size_t)w*h*4),*s=malloc((size_t)stride*h*4);assert(a&&s);
        for(unsigned j=0;j<h;j++){for(unsigned i=0;i<w;i++)a[j*w+i]=s[j*stride+i]=rng();for(unsigned i=w;i<stride;i++)s[j*stride+i]=rng();}
        equal(reference(a,s,w,h,stride),selected(a,s,w,h,stride));cases++;
        for(unsigned k=0;k<24;k++){
            unsigned x=rng()%w,y=rng()%h;
            s[y*stride+x]^=k%2?0xff000000u:0x00000001u;
            equal(reference(a,s,w,h,stride),selected(a,s,w,h,stride));cases++;
        }
        for(unsigned j=0;j<h;j++)for(unsigned i=0;i<w;i++)s[j*stride+i]=~a[j*w+i];
        equal(reference(a,s,w,h,stride),selected(a,s,w,h,stride));cases++;
        free(a);free(s);
    }
    printf("R738 exact bounds: %u differential cases PASS (odd sizes, padding, RGB, alpha, dense and empty)\n",cases);
    unsigned w=1920,h=1080,stride=w+13;
    uint32_t *a=calloc((size_t)w*h,4),*s=calloc((size_t)stride*h,4);assert(a&&s);
    for(unsigned mode=0;mode<4;mode++){
        memset(s,0,(size_t)stride*h*4);
        for(unsigned y=0;y<h;y++){
            if(mode==1)s[y*stride+w/2+(y%5)]=0xff123456u;
            if(mode==2&&y%17==0)s[y*stride+(y*17)%w]=0xff123456u;
            if(mode==3)for(unsigned x=0;x<w;x++)s[y*stride+x]=0xff123456u;
        }
        equal(reference(a,s,w,h,stride),selected(a,s,w,h,stride));
        double times[2]={0,0};
        for(unsigned k=0;k<120;k++)for(unsigned j=0;j<2;j++){
            unsigned v=j^(k&1u);__asm__ volatile("" : : "r"(a), "r"(s) : "memory");double t=now();Box b=v?selected(a,s,w,h,stride):reference(a,s,w,h,stride);times[v]+=now()-t;sink+=b.x0+b.y0+b.x1+b.y1;
        }
        printf("R738 1920x1080 %s: old %.4f ms, new %.4f ms (120 calls each)\n",(const char*[]){"unchanged","center stripe","sparse scattered","dense"}[mode],times[0]*1000/120,times[1]*1000/120);
    }
    free(a);free(s);return 0;
}
