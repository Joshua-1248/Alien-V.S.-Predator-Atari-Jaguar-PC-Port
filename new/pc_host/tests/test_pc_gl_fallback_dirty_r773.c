/* R773: exact fallback dirty-rectangle differential and CPU-only timing. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../src/pc_gl_fg_dirty_r738.h"
static uint32_t rng_state=0x77312345u;
static uint32_t rng(void){rng_state^=rng_state<<13;rng_state^=rng_state>>17;rng_state^=rng_state<<5;return rng_state;}
static AvpGLDirtyBoxR758 reference(const uint32_t*a,const uint32_t*b,unsigned w,unsigned h){
    AvpGLDirtyBoxR758 d={w,h,0,0};
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)if(a[(size_t)y*w+x]!=b[(size_t)y*w+x])avp_gl_fg_union_r758(&d,x,y,x+1,y+1);
    return d;
}
static __attribute__((noinline)) AvpGLDirtyBoxR758 previous(const uint32_t*a,const uint32_t*b,unsigned w,unsigned h){
    AvpGLDirtyBoxR758 d;avp_gl_fg_dirty_r738(a,b,w,h,w,&d.x0,&d.y0,&d.x1,&d.y1);return d;
}
static __attribute__((noinline)) AvpGLDirtyBoxR758 current(const uint32_t*a,const uint32_t*b,unsigned w,unsigned h){
    AvpGLDirtyBoxR758 d;avp_gl_art_dirty_r762(a,b,w,h,&d.x0,&d.y0,&d.x1,&d.y1);return d;
}
static void eq(AvpGLDirtyBoxR758 a,AvpGLDirtyBoxR758 b){assert(a.x0==b.x0&&a.y0==b.y0&&a.x1==b.x1&&a.y1==b.y1);}
static double now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return t.tv_sec+t.tv_nsec*1e-9;}
static volatile unsigned sink;
int main(int argc,char**argv){
    (void)argv;uint64_t words=0;unsigned cases=0;
    const unsigned dims[][2]={{1,1},{3,19},{320,51},{320,52},{320,240},{640,480},{960,720},{1920,1080},{2560,1440}};
    for(unsigned k=0;k<sizeof(dims)/sizeof(dims[0]);k++){
        unsigned w=dims[k][0],h=dims[k][1];size_t n=(size_t)w*h;
        uint32_t*a=malloc(n*4u),*b=malloc(n*4u),*snapshot=malloc(n*4u);assert(a&&b&&snapshot);
        for(size_t i=0;i<n;i++)a[i]=rng();
        for(unsigned j=0;j<48;j++){
            memcpy(b,a,n*4u);memcpy(snapshot,a,n*4u);
            if(j==47)for(size_t i=0;i<n;i++)b[i]=~a[i];
            else if(j==46)for(unsigned x=0;x<w;x++)b[(size_t)(h/2)*w+x]^=1u;
            else if(j==45)b[n-1]^=0x1000000u;
            else for(unsigned i=0;i<j%13;i++)b[rng()%n]^=(i&1)?0x1000000u:1u;
            AvpGLDirtyBoxR758 d=current(a,b,w,h);eq(d,previous(a,b,w,h));eq(d,reference(a,b,w,h));
            size_t copied=avp_gl_fg_snapshot_copy_r759(snapshot,b,w,h,w,1,d);
            assert(copied==(d.x1?(size_t)(d.x1-d.x0)*(d.y1-d.y0)*4u:0));assert(!memcmp(snapshot,b,n*4u));
            cases++;words+=n;
        }
        free(snapshot);free(a);free(b);
    }
    printf("R773: %u exact dirty-bound and snapshot cases, %llu reference pixel positions PASS\n",cases,(unsigned long long)words);
    if(argc>1)return 0;
    const unsigned resolutions[][2]={{960,720},{1920,1080},{2560,1440}};
    for(unsigned k=0;k<3;k++){
        unsigned w=resolutions[k][0],h=resolutions[k][1];size_t n=(size_t)w*h;uint32_t*a=malloc(n*4u),*b=malloc(n*4u);assert(a&&b);
        for(size_t i=0;i<n;i++)a[i]=rng();
        for(unsigned mode=0;mode<5;mode++){
            memcpy(b,a,n*4u);if(mode==1)b[0]^=1u;if(mode==2)b[n/2+w/2]^=1u;if(mode==3)b[n-1]^=1u;if(mode==4)for(size_t i=0;i<n;i++)b[i]=~a[i];
            eq(previous(a,b,w,h),current(a,b,w,h));double t[2]={0};
            for(unsigned j=0;j<100;j++)for(unsigned i=0;i<2;i++){
                unsigned v=i^(j&1u);__asm__ volatile(""::"r"(a),"r"(b):"memory");double start=now();AvpGLDirtyBoxR758 d=v?current(a,b,w,h):previous(a,b,w,h);t[v]+=now()-start;sink+=d.x0+d.x1+d.y0+d.y1;
            }
            printf("%ux%u %s: %.6f -> %.6f ms (100 calls each)\n",w,h,(const char*[]){"unchanged","first","middle","last","dense"}[mode],t[0]*10,t[1]*10);
        }
        free(a);free(b);
    }return 0;
}
