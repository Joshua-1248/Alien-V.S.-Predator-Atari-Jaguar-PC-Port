/* R762 source-art dirty bounds: exact differential tests and isolated timings. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../src/pc_gl_fg_dirty_r738.h"
static uint32_t seed=0x76212345;
static uint32_t rng(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static AvpGLDirtyBoxR758 reference(const uint32_t *a,const uint32_t *b,unsigned w,unsigned h){
    AvpGLDirtyBoxR758 d={w,h,0,0};
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)if(a[(size_t)y*w+x]!=b[(size_t)y*w+x])avp_gl_fg_union_r758(&d,x,y,x+1,y+1);
    return d;
}
static __attribute__((noinline)) AvpGLDirtyBoxR758 old(const uint32_t*a,const uint32_t*b,unsigned w,unsigned h){
    AvpGLDirtyBoxR758 d={w,h,0,0};
    if(w&&h&&memcmp(a,b,(size_t)w*h*4u))avp_gl_fg_dirty_r738(a,b,w,h,w,&d.x0,&d.y0,&d.x1,&d.y1);
    return d;
}
static __attribute__((noinline)) AvpGLDirtyBoxR758 selected(const uint32_t*a,const uint32_t*b,unsigned w,unsigned h){
    AvpGLDirtyBoxR758 d;avp_gl_art_dirty_r762(a,b,w,h,&d.x0,&d.y0,&d.x1,&d.y1);return d;
}
static void equal(AvpGLDirtyBoxR758 a,AvpGLDirtyBoxR758 b){assert(a.x0==b.x0&&a.x1==b.x1&&a.y0==b.y0&&a.y1==b.y1);}
static double now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return t.tv_sec+t.tv_nsec*1e-9;}
static volatile unsigned sink;
int main(int argc,char**argv){
    (void)argv;unsigned cases=0;uint64_t words=0;
    const unsigned dims[][2]={{1,1},{3,19},{17,1025},{63,263},{64,257},{65,259},{127,131},{255,257},{256,257},{257,255},{512,512},{1024,127},{16383,3},{16384,3},{16385,3},{32769,2}};
    for(unsigned k=0;k<sizeof(dims)/sizeof(dims[0]);k++){
        unsigned w=dims[k][0],h=dims[k][1];size_t n=(size_t)w*h;
        uint32_t *a=malloc(n*4),*b=malloc(n*4);assert(a&&b);
        for(size_t i=0;i<n;i++)a[i]=rng();
        for(unsigned i=0;i<256;i++){
            memcpy(b,a,n*4);
            unsigned changes=i%17;
            for(unsigned j=0;j<changes;j++)b[rng()%n]^=(j&1)?0x01000000u:0x00000001u;
            if(i==255)for(size_t j=0;j<n;j++)b[j]=~a[j];
            equal(reference(a,b,w,h),selected(a,b,w,h));cases++;words+=n;
        }
        free(a);free(b);
    }
    equal(selected(NULL,NULL,0,3),reference(NULL,NULL,0,3));equal(selected(NULL,NULL,3,0),reference(NULL,NULL,3,0));cases+=2;
    printf("R762 %u exact bounds cases, %llu word positions PASS\n",cases,(unsigned long long)words);
    if(argc>1)return 0;
    for(unsigned w=128;w<=1024;w*=4){
        unsigned h=w;size_t n=(size_t)w*h;uint32_t*a=malloc(n*4),*b=malloc(n*4);assert(a&&b);
        for(size_t i=0;i<n;i++)a[i]=rng();
        for(unsigned mode=0;mode<6;mode++){
            memcpy(b,a,n*4);
            if(mode==1)b[0]^=1;
            if(mode==2)b[n/2+w/2]^=1;
            if(mode==3)b[n-1]^=1;
            if(mode==4){b[0]^=1;b[n-1]^=1;}
            if(mode==5)for(size_t i=0;i<n;i++)b[i]=~a[i];
            equal(old(a,b,w,h),selected(a,b,w,h));double ms[2]={0};
            for(unsigned j=0;j<300;j++)for(unsigned k=0;k<2;k++){
                unsigned v=k^(j&1);__asm__ volatile("" : : "r"(a),"r"(b):"memory");double t=now();AvpGLDirtyBoxR758 d=v?selected(a,b,w,h):old(a,b,w,h);ms[v]+=now()-t;sink+=d.x0+d.x1+d.y0+d.y1;
            }
            printf("%ux%u %s: %.6f -> %.6f ms\n",w,h,(const char*[]){"unchanged","first","middle","last","opposite corners","dense"}[mode],ms[0]*1000/300,ms[1]*1000/300);
        }free(a);free(b);
    }return 0;
}
