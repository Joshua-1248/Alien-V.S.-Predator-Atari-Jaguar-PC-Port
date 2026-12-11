#include "jaguar/avp_gpu/native_cry_flat_row.h"
#include "game_micro_optimization/point_floor_row.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);return 1;}}while(0)
static u32 rng=0xa550ac33u;
static u32 rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static u32 lut[65536],rgb[2560],expected[2560];
static u16 words[2560],tex[128*128],legacy[128*128];
static u8 valid[320],art[128*128*3],alpha[128*128],maze[64*64*8];
int main(void){
    for(unsigned i=0;i<65536;i++)lut[i]=avp_native_cry_rgb((u16)i);
    for(unsigned i=0;i<128*128;i++){tex[i]=(u16)rnd();legacy[i]=(u16)rnd();alpha[i]=255;}
    for(unsigned i=0;i<sizeof art;i++)art[i]=(u8)rnd();
    for(unsigned i=0;i<sizeof maze;i++)maze[i]=(u8)(rnd()%8u);
    AvpGpuRgbImage exact={128,128,art,tex,NULL},approx={128,128,art,legacy,NULL},replacement={128,128,art,NULL,NULL},with_alpha={128,128,art,NULL,alpha};
    AvpNativeFlatBinding bindings[256]={0};const AvpGpuRgbImage *images[256]={0};unsigned rotations[256]={0};
    for(unsigned i=1;i<8;i++){
        bindings[i].image=i<=4?&exact:i==5?&approx:i==6?&replacement:&with_alpha;
        bindings[i].native_words=i<=4?tex:i==7?tex:NULL;
        bindings[i].rotation=rotations[i]=(i-1u)&3u;images[i]=bindings[i].image;
    }
    unsigned long long total=0,authoritative=0,fallback=0,holes=0;
    static const unsigned widths[]={320,853,1920,2560};
    for(unsigned w=0;w<4;w++)for(unsigned n=0;n<2400;n++){
        const unsigned width=widths[w],ceil=n&1u,clear=(n>>1)&1u;
        const double wx=(int)(rnd()%76000u)/1000.0-6,wy=(int)(rnd()%76000u)/1000.0-6;
        const double dx=n%9==0?0.0:((int)(rnd()%1501u)-750)/90000.0,dy=n%11==0?0.0:((int)(rnd()%1501u)-750)/90000.0;
        const int delta=(int)(rnd()%601u)-300;u8 shades[256];avp_gpu_host_flat_row_shades(shades,delta);
        AvpNativeCrySurface s={rgb,words,valid,width};avp_native_cry_begin(&s);
        for(unsigned x=0;x<width;x++){rgb[x]=expected[x]=lut[0x1234];avp_native_cry_store(&s,x,0x1234);}
        CHECK(avp_native_cry_flat_row(&s,0,width,maze,64,64,ceil,wx,wy,dx,dy,bindings,shades,lut,clear));
        avp_micro_point_floor_row_impl(expected,width,maze,64,64,ceil,wx,wy,dx,dy,images,rotations,shades,lut,clear);
        double px=wx,py=wy;
        for(unsigned x=0;x<width;x++,px+=dx,py+=dy){
            int ix,iy;unsigned id=0;
            if(avp_gpu_floor_valid_cell(px,py,64,64,&ix,&iy))id=maze[((size_t)iy*64u+(unsigned)ix)*8u+(ceil?4u:5u)];
            if(id>=1u&&id<=4u){
                unsigned tx=(unsigned)((px-ix)*128),ty=(unsigned)((py-iy)*128),u=tx,v=ty;
                if(id==2){tx=v;ty=127-u;}else if(id==3){tx=127-u;ty=127-v;}else if(id==4){tx=127-v;ty=u;}
                u16 raw=tex[ty*128u+tx];int y=(raw&255u)+delta;if(y<0)y=0;if(y>255)y=255;
                CHECK(avp_native_cry_valid(&s,x)&&words[x]==((raw&0xff00u)|(unsigned)y));authoritative++;
            }else if(id){CHECK(!avp_native_cry_valid(&s,x));fallback++;}
            else{CHECK(avp_native_cry_valid(&s,x)==!clear);if(!clear)CHECK(words[x]==0x1234);holes++;}
            total++;
        }
        avp_native_cry_publish(&s);
        for(unsigned x=0;x<width;x++)CHECK(rgb[x]==expected[x]);
        CHECK(!avp_native_cry_flat_row(&s,width,1,maze,64,64,ceil,wx,wy,dx,dy,bindings,shades,lut,clear));
    }
    printf("R550 row parity %llu pixels; exact %llu RGB fallback %llu holes %llu PASS\n",total,authoritative,fallback,holes);
    return 0;
}
