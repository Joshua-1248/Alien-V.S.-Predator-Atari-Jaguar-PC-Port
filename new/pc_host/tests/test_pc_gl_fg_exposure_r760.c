/* R760: one-axis exposures, independent exhaustive small-rectangle oracle. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include "../src/pc_gl_fg_dirty_r738.h"
static unsigned inside(AvpGLDirtyBoxR758 a,unsigned x,unsigned y){return x>=a.x0&&x<a.x1&&y>=a.y0&&y<a.y1;}
int main(void){
    enum {W=5,H=5,S=8};uint32_t old[W*H],src[S*H];
    unsigned long long cases=0,pixels=0;
    for(unsigned ax=0;ax<W;ax++)for(unsigned ay=0;ay<H;ay++)
    for(unsigned ar=ax+1;ar<=W;ar++)for(unsigned ab=ay+1;ab<=H;ab++)
    for(unsigned bx=0;bx<W;bx++)for(unsigned by=0;by<H;by++)
    for(unsigned br=bx+1;br<=W;br++)for(unsigned bb=by+1;bb<=H;bb++){
        AvpGLDirtyBoxR758 a={ax,ay,ar,ab},b={bx,by,br,bb};
        unsigned aw=ar-ax,bw=br-bx,bh=bb-by;
        for(unsigned y=0;y<ab-ay;y++)for(unsigned x=0;x<aw;x++)old[y*aw+x]=((ay+y)*S+ax+x)*0x01010101u;
        for(unsigned m=0;m<=bw*bh;m++){
            for(unsigned i=0;i<S*H;i++)src[i]=i*0x01010101u;
            if(m<bw*bh)src[(by+m/bw)*S+bx+m%bw]^=0x80000000u;
            AvpGLDirtyBoxR758 d=avp_gl_fg_moved_r758(old,a,src+by*S+bx,S,b),ref={bw,bh,0,0};
            for(unsigned y=0;y<bh;y++)for(unsigned x=0;x<bw;x++){
                if(!inside(a,bx+x,by+y)||old[(by+y-ay)*aw+bx+x-ax]!=src[(by+y)*S+bx+x]){
                    if(x<ref.x0)ref.x0=x;if(y<ref.y0)ref.y0=y;
                    if(x+1>ref.x1)ref.x1=x+1;if(y+1>ref.y1)ref.y1=y+1;
                }pixels++;
            }
            assert(d.x0==ref.x0&&d.x1==ref.x1&&d.y0==ref.y0&&d.y1==ref.y1);cases++;
        }
    }
    printf("R760: %llu exhaustive small-box cases; %llu compared pixels\n",cases,pixels);
}
