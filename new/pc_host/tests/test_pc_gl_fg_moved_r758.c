/* Compare the moved-box upload planner against an independent pixel oracle.
 * Include unknown old-exterior texels even when their new alpha is zero. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/pc_gl_fg_dirty_r738.h"
static uint32_t seed=0x68715708;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static AvpGLDirtyBoxR758 box(unsigned w,unsigned h){
    unsigned x=rnd()%w,y=rnd()%h;
    return (AvpGLDirtyBoxR758){x,y,x+1+rnd()%(w-x),y+1+rnd()%(h-y)};
}
static int inside(AvpGLDirtyBoxR758 a,unsigned x,unsigned y){return x>=a.x0&&x<a.x1&&y>=a.y0&&y<a.y1;}
int main(void){
    uint32_t old[97*81],src[104*81];uint64_t compared=0;
    for(unsigned c=0;c<40000;c++){
        const unsigned w=1+rnd()%97,h=1+rnd()%81,stride=w+rnd()%8;
        AvpGLDirtyBoxR758 a=box(w,h),b=box(w,h);
        if(c%5==0)b=a;
        if(c%5==1){b.x0=a.x0+rnd()%(a.x1-a.x0);b.y0=a.y0+rnd()%(a.y1-a.y0);b.x1=a.x1;b.y1=a.y1;}
        if(c%5==2){b=a;b.x0=rnd()%(a.x0+1);}
        unsigned aw=a.x1-a.x0,bw=b.x1-b.x0,bh=b.y1-b.y0;
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<stride;x++)src[(size_t)y*stride+x]=rnd();
        for(unsigned y=a.y0;y<a.y1;y++)for(unsigned x=a.x0;x<a.x1;x++)old[(size_t)(y-a.y0)*aw+x-a.x0]=src[(size_t)y*stride+x];
        for(unsigned j=0;j<c%13;j++){
            size_t i=(size_t)(b.y0+rnd()%bh)*stride+b.x0+rnd()%bw;
            src[i]^=(c%2?0xff000000u:0x00ffffffu);
        }
        const uint32_t *p=src+(size_t)b.y0*stride+b.x0;
        AvpGLDirtyBoxR758 d=avp_gl_fg_moved_r758(old,a,p,stride,b),ref={bw,bh,0,0};
        for(unsigned y=0;y<bh;y++)for(unsigned x=0;x<bw;x++){
            unsigned gx=b.x0+x,gy=b.y0+y;
            if(!inside(a,gx,gy)||old[(size_t)(gy-a.y0)*aw+gx-a.x0]!=p[(size_t)y*stride+x]){
                if(x<ref.x0)ref.x0=x;if(y<ref.y0)ref.y0=y;
                if(x+1>ref.x1)ref.x1=x+1;if(y+1>ref.y1)ref.y1=y+1;
            }
            compared++;
        }
        assert(d.x0==ref.x0&&d.y0==ref.y0&&d.x1==ref.x1&&d.y1==ref.y1);
    }
    printf("R758 moved foreground: 40000 exact differential cases, %llu pixels\\n",(unsigned long long)compared);
    return 0;
}
