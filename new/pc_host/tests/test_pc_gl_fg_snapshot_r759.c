/* R759 packed snapshot update oracle, independent of the GL driver. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/pc_gl_fg_dirty_r738.h"
static uint32_t seed=0xd381ea45u;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
int main(void){
    uint32_t src[104*81],ref[97*81];uint64_t checked=0,bytes=0,baseline=0;unsigned no_write=0;
    for(unsigned c=0;c<50000;c++){
        const unsigned w=2+rnd()%96,h=2+rnd()%80,stride=w+rnd()%8;
        unsigned x=rnd()%w,y=rnd()%h;
        AvpGLDirtyBoxR758 a={x,y,x+1+rnd()%(w-x),y+1+rnd()%(h-y)},b=a;
        if(c%4==0)b.y1=y+1+rnd()%(h-y);
        if(c%4==1){b.y1=y+1+rnd()%(h-y);b.x1=x+1+rnd()%(w-x);}
        if(c%4==2){b.y0=rnd()%h;b.y1=b.y0+1+rnd()%(h-b.y0);}
        if(c%4==3){b.x0=rnd()%w;b.x1=b.x0+1+rnd()%(w-b.x0);}
        unsigned aw=a.x1-a.x0,ah=a.y1-a.y0,bw=b.x1-b.x0,bh=b.y1-b.y0;
        size_t an=(size_t)aw*ah,bn=(size_t)bw*bh,capacity=an>bn?an:bn;
        uint32_t *old=malloc((capacity+2)*4u);assert(old);old[0]=old[capacity+1]=0xdeadbeefu;
        for(unsigned i=0;i<stride*h;i++)src[i]=rnd();
        for(unsigned j=0;j<ah;j++)memcpy(old+1+(size_t)j*aw,src+(size_t)(a.y0+j)*stride+a.x0,aw*4u);
        for(unsigned i=0;i<c%7;i++)src[(size_t)(b.y0+rnd()%bh)*stride+b.x0+rnd()%bw]^=0xff000001u;
        const uint32_t *p=src+(size_t)b.y0*stride+b.x0;
        const int valid=(c%19)!=0;
        const int same=avp_gl_fg_snapshot_layout_r759(valid,a,b);
        AvpGLDirtyBoxR758 d=valid?avp_gl_fg_moved_r758(old+1,a,p,stride,b):(AvpGLDirtyBoxR758){0,0,bw,bh};
        for(unsigned j=0;j<bh;j++)memcpy(ref+(size_t)j*bw,p+(size_t)j*stride,bw*4u);
        size_t n=avp_gl_fg_snapshot_copy_r759(old+1,p,bw,bh,stride,same,d);
        assert(n==(same?(d.x1?(size_t)(d.x1-d.x0)*(d.y1-d.y0)*4:0):bn*4));
        assert(!memcmp(old+1,ref,bn*4u));assert(old[0]==0xdeadbeefu&&old[capacity+1]==0xdeadbeefu);
        checked+=bn;bytes+=n;baseline+=bn*4u;if(!n)no_write++;
        free(old);
    }
    printf("R759: 50000 cases, %llu pixels, %llu snapshot bytes vs %llu full-repack bytes, %u zero-write cases\n",(unsigned long long)checked,(unsigned long long)bytes,(unsigned long long)baseline,no_write);
}
