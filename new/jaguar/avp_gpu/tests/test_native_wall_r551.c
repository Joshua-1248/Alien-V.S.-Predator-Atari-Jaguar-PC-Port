#include "../native_cry_wall_column.h"
#include "game_micro_optimization/opaque_wall_fast.h"
#include <assert.h>
#include <stdio.h>
#include <float.h>
#include <string.h>
#define W 17u
#define H 229u
#define N (W*H)
static u16 tex[16384],words[N],expected[N];
static u8 bits[(N+7)/8],valid[N];
static u32 rgb[N],ref[N],lut[65536];
static float depth[N],depref[N],initial[N];
static unsigned seed=551;
static unsigned rnd(void){seed=seed*1664525u+1013904223u;return seed;}
int main(void){
    AvpNativeCrySurface s={rgb,words,bits,N};
    size_t checks=0,fast=0,alpha_checks=0,native_checks=0;
    for(unsigned i=0;i<65536;i++)lut[i]=avp_native_cry_rgb((u16)i);
    for(unsigned i=0;i<16384;i++)tex[i]=(u16)(rnd()>>16);
    for(unsigned k=0;k<3000;k++){
        unsigned x=(rnd()>>16)%W,tx=(rnd()>>16)%128;
        int h=1+(int)((rnd()>>16)%1000),base=(int)((rnd()>>16)%700)-350;
        int lo=(int)((rnd()>>16)%H),hi=lo+1+(int)((rnd()>>16)%(H-lo));
        int shift=(int)((rnd()>>16)%257)-128,shade=(int)((rnd()>>16)%601)-300;
        int fresh=k%3==0; float z=5.0f;
        avp_native_cry_begin(&s);
        for(unsigned i=0;i<N;i++){
            expected[i]=words[i]=(u16)(rnd()>>16); valid[i]=(u8)((rnd()>>16)&1);
            rgb[i]=ref[i]=lut[words[i]]; avp_native_cry_set_valid(&s,i,valid[i]);
            depth[i]=depref[i]=initial[i]=fresh?FLT_MAX:(float)((rnd()>>16)%11);
        }
        assert(avp_native_cry_wall128(&s,depth,W,x,lo,hi,base,h,tex,tx,shift,shade,z,fresh));
        if(h>=128){
            if(fresh)avp_micro_opaque_wall128_fresh(ref,depref,W,x,lo,hi,base,h,tex,tx,shift,shade,lut,z);
            else avp_micro_opaque_wall128(ref,depref,W,x,lo,hi,base,h,tex,tx,shift,shade,lut,z);
            fast++;
        }
        for(unsigned i=0;i<N;i++){
            int y=(int)(i/W);float d=initial[i];
            if(i%W==x&&y>=lo&&y<hi&&(fresh||d>z)){
                int ty=(int)((((int64_t)y-base)*2+1)*128/((int64_t)h*2))+shift;
                if(ty<0)ty=0;
                if(ty>127)ty=127;
                u16 c=tex[ty*128+tx];int v=(int)(c&255u)+shade;
                if(v<0)v=0;
                if(v>255)v=255;
                expected[i]=(u16)((c&0xff00u)|v);valid[i]=1;d=z;
            }
            assert(words[i]==expected[i]&&avp_native_cry_valid(&s,i)==valid[i]&&depth[i]==d);
            native_checks++;
        }
        avp_native_cry_publish(&s);
        if(h>=128)for(unsigned i=0;i<N;i++){assert(rgb[i]==ref[i]&&depth[i]==depref[i]);checks++;}
        for(unsigned i=0;i<N;i++){
            if(i%W!=x||i/W<(unsigned)lo||i/W>=(unsigned)hi){assert(words[i]==expected[i]&&avp_native_cry_valid(&s,i)==valid[i]);}
        }
    }
    for(unsigned a=0;a<256;a++){
        avp_native_cry_store(&s,0,0x1234);rgb[0]=0xabcdef;depth[0]=10;
        u32 bg=lut[0x1234],fg=0xabcdef,expect=avp_gpu_hires_alpha_blend(bg,fg,a);
        assert(avp_native_cry_wall_rgb(&s,depth,0,5,fg,a)==(a!=0));
        assert(avp_native_cry_get_rgb(&s,0)==expect&&avp_native_cry_valid(&s,0)==(a==0));
        assert(depth[0]==(a?5:10));alpha_checks++;
    }
    printf("fast columns=%zu framebuffer RGB/depth comparisons=%zu native word/valid/depth comparisons=%zu alpha=%zu PASS\n",fast,checks,native_checks,alpha_checks);
}
