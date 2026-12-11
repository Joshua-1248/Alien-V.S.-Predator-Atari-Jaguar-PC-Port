#include "../native_cry_aaf_sprite.h"
#include "jaguar/avp_resources.h"
#include "jaguar/avp_gpu/sprite_sampling.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#define W 83u
#define H 67u
#define N (W*H)
static u16 dense[256][256],expected[N],words[N];
static u32 rgb[N],initial_rgb[N];
static u8 valid[(N+7)/8],ev[N],coverage[N],ec[N];
static double z[W];static float occ[N];
static uint64_t frames,columns,empty,invalid,source_words,zero,source_checks,screen_checks,writes,alpha_checks;
static unsigned read16(const u8 *p){return ((unsigned)p[0]<<8)|p[1];}
static size_t read32(const u8 *p){return (size_t)p[0]*16777216u+(size_t)p[1]*65536u+(size_t)p[2]*256u+p[3];}
static void dense_decode(const u8 *d,size_t n,unsigned fi,int *left,int *right){
    memset(dense,0,sizeof dense);
    size_t fo=read32(d+4u+4u*fi);assert(fo+2<=n);
    *left=(int)(int8_t)d[fo];*right=(int)(int8_t)d[fo+1];
    int width=*right-*left;assert(width>0&&fo+2u+2u*(unsigned)width<=n);
    for(int i=0;i<width;i++){
        columns++;size_t rel=read16(d+fo+2u+2u*(unsigned)i),p=fo+rel;
        if(!rel){empty++;continue;}
        if(rel<2u+2u*(unsigned)width||p+2>n){invalid++;continue;}
        int t=(int)(int8_t)d[p],b=(int)(int8_t)d[p+1];
        if(b<=t||p+2u+2u*(unsigned)(b-t)>n){invalid++;continue;}
        for(int j=t;j<b;j++){
            u16 cry=(u16)read16(d+p+2u+2u*(unsigned)(j-t));
            dense[j+128][*left+i+128]=cry;source_words++;zero+=cry==0;
        }
    }
}
static u32 color(u16 v){u8 r,g,b;avp_jaguar_cry16_to_rgb(v,&r,&g,&b);return ((u32)r<<16)|((u32)g<<8)|b;}
static void init(AvpNativeCrySurface *s){
    avp_native_cry_begin(s);memset(coverage,0,N);memset(ec,0,N);
    for(unsigned i=0;i<N;i++){
        initial_rgb[i]=rgb[i]=(i*7919u)&0xffffffu;
        expected[i]=words[i]=(u16)(i*1237u+0x8000u);ev[i]=(u8)(i%3u!=0u);
        if(ev[i])avp_native_cry_store(s,i,expected[i]);
        occ[i]=i%7u==0?0.8f:i%5u==0?1.5f:FLT_MAX;
    }
    for(unsigned x=0;x<W;x++)z[x]=x%11u==0?1.0:3.0;
}
static void check_draw(AvpNativeCrySurface *s,const AvpNativeAafFrame *f,int left,int right,unsigned mode){
    const double sx[]={0.37,0.81,1.0,1.7,2.8,4.1},sy[]={0.51,1.0,0.78,2.2,1.6,3.3};
    const double cx[]={41.25,6.5,79.125,33.5,-9.75,62.125},cy[]={33.5,59.25,12.125,4.5,39.0,74.0};
    int mirror=(int)(mode&1u);double depth=1.5;
    init(s);
    size_t count=avp_native_aaf_draw(s,W,H,f,cx[mode],cy[mode],sx[mode],sy[mode],mirror,depth,z,occ,coverage),want=0;
    /* Independent dense frame oracle. Existing R544 pixel-centre sampling
     * functions and original occlusion comparisons drive the expected image. */
    for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++){
        size_t at=(size_t)y*W+x;
        int u=avp_gpu_sprite_sample_coord((int)x,cx[mode],sx[mode]);
        int v=avp_gpu_sprite_sample_coord((int)y,cy[mode],sy[mode]);
        if(u>=left&&u<right&&v>=-128&&v<=127&&depth<z[x]&&
           (occ[at]==FLT_MAX||!((float)depth>=occ[at]))){
            if(mirror)u=left+right-1-u;
            u16 cry=dense[v+128][u+128];
            if(cry){expected[at]=cry;ev[at]=ec[at]=1;want++;}
        }
        assert(coverage[at]==ec[at]);assert(avp_native_cry_valid(s,at)==ev[at]);
        assert(words[at]==expected[at]);assert(rgb[at]==initial_rgb[at]);
        assert(avp_native_cry_get_rgb(s,at)==(ev[at]?color(expected[at]):initial_rgb[at]));screen_checks++;
    }
    assert(count==want);writes+=want;
    avp_native_cry_publish(s);
    for(unsigned i=0;i<N;i++)assert(rgb[i]==(ev[i]?color(expected[i]):initial_rgb[i]));
}
static void test_rgb(AvpNativeCrySurface *s){
    for(unsigned a=0;a<256;a++){
        init(s);size_t at=1;u32 bg=color(words[at]),fg=a%2u?bg:0xb21f3au;
        u32 want=0;for(unsigned shift=0;shift<24;shift+=8)want|=((((bg>>shift)&255u)*(255u-a)+((fg>>shift)&255u)*a+127u)/255u)<<shift;
        assert(avp_native_aaf_rgb(s,at,fg,a,coverage)==(a!=0u));
        assert(avp_native_cry_valid(s,at)==(a==0u));assert(coverage[at]==(a!=0u));
        assert(avp_native_cry_get_rgb(s,at)==want);alpha_checks++;
    }
}
static void test_malformed(AvpNativeCrySurface *s){
    /* One frame, width 1, one nonzero CRY word with intensity zero.
     * Visually black must still cover and retain exact native provenance. */
    const u8 d[]={0,1,0,0,0,0,0,8,0,1,0,4,0,1,0x80,0};
    AvpNativeAafFrame f;assert(avp_native_aaf_frame(&f,d,sizeof d,0));
    assert(avp_native_aaf_sample(&f,0,0,0)==0x8000);
    init(s);assert(avp_native_aaf_draw(s,W,H,&f,1,1,1,1,0,0.5,NULL,NULL,coverage)==1);
    assert(words[W+1]==0x8000&&coverage[W+1]&&avp_native_cry_valid(s,W+1));
    for(size_t n=0;n<sizeof d;n++)assert(!avp_native_aaf_frame(&f,d,n,0));
    assert(!avp_native_aaf_frame(&f,d,sizeof d,1));
    assert(!avp_native_aaf_frame(&f,NULL,0,0));
    assert(!avp_native_aaf_draw(s,W,H,&f,NAN,0,1,1,0,1,NULL,NULL,NULL));
    assert(!avp_native_aaf_draw(s,W,H,&f,0,0,0,1,0,1,NULL,NULL,NULL));
}
int main(int argc,char **argv){
    assert(argc==2);FILE *in=fopen(argv[1],"rb");assert(in);
    AvpRomImage rom={0};rom.size=4194304u;rom.data=malloc(rom.size);assert(rom.data);
    assert(fread(rom.data,1,rom.size,in)==rom.size&&fgetc(in)==EOF);fclose(in);
    AvpNativeCrySurface s={rgb,words,valid,N};
    for(unsigned sheet=0;sheet<63;sheet++){
        u8 *d=NULL;size_t n=0;assert(avp_resources_decode_aaf(&rom,sheet,&d,&n));
        unsigned nf=read16(d);assert(nf&&4u+4u*nf<=n);
        for(unsigned fi=0;fi<nf;fi++){
            AvpNativeAafFrame f;int l,r;dense_decode(d,n,fi,&l,&r);
            assert(avp_native_aaf_frame(&f,d,n,fi));assert(f.left==l&&f.right==r);frames++;
            if(f.invalid_columns)printf("sheet=%u frame=%u skipped_columns=%u\n",sheet,fi,f.invalid_columns);
            for(int y=-128;y<128;y++)for(int x=-128;x<128;x++){
                assert(avp_native_aaf_sample(&f,x,y,0)==dense[y+128][x+128]);
                u16 m=x>=l&&x<r?dense[y+128][l+r-1-x+128]:0;
                assert(avp_native_aaf_sample(&f,x,y,1)==m);source_checks+=2;
            }
            for(unsigned mode=0;mode<6;mode++)check_draw(&s,&f,l,r,mode);
        }
        free(d);
    }
    assert(frames==210&&invalid==2&&empty==57&&source_words==826438&&zero==209428);
    test_rgb(&s);test_malformed(&s);free(rom.data);
    printf("sheets=63 frames=%"PRIu64" columns=%"PRIu64" empty=%"PRIu64" skipped=%"PRIu64" words=%"PRIu64" zero=%"PRIu64" opaque=%"PRIu64"\n",frames,columns,empty,invalid,source_words,zero,source_words-zero);
    printf("source_samples=%"PRIu64" screen_pixels=%"PRIu64" covered_writes=%"PRIu64" alpha_cases=%"PRIu64"\n",source_checks,screen_checks,writes,alpha_checks);
    puts("PASS: dense oracle, mirror, clipping, depth, coverage, CRY preservation, RGB fallback, malformed and opaque black tests");return 0;
}
