#include "../native_cry_vmode.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <zlib.h>
static u8 rom[4194304],q[131072],exe[131072];
static uint64_t pixels,exact_words,fallback_words,old_diffs,normal,pairs,full_pixels;
static u16 be16(const u8 *p){return (u16)((unsigned)p[0]*256u+p[1]);}
static unsigned sat(int x,unsigned hi){return x<0?0u:(unsigned)x>hi?hi:(unsigned)x;}
static int sign(unsigned x,unsigned half){return x>=half?(int)x-(int)(2*half):(int)x;}
static u16 blend(u16 a,u16 b){return (u16)((sat((a>>12)+sign(b>>12,8),15)<<12)|(sat(((a>>8)&15)+sign((b>>8)&15,8),15)<<8)|sat((a&255)+sign(b&255,128),255));}
static u16 inverse(u32 c){unsigned r=(c>>16)&255,g=(c>>8)&255,b=c&255;unsigned y=r>g?r:g;if(b>y)y=b;if(!y)return 0;unsigned k=65280/y;unsigned nr=(r*k)/256,ng=(g*k)/256,nb=(b*k)/256;unsigned chroma=r==y?q[256*ng+nb]:g==y?q[65536+256*nb+nr]:(q[256*ng+nr]^240);return (u16)(256*chroma+y);}
static u32 rgb16(u16 a){return ((u32)(a&0xf800)<<8)|((u32)(a&63)<<10)|((u32)(a&0x7c0)>>3);}
static u32 rgb24(u16 a,u16 b){return (u32)(a&255)*65536u+(a&0xff00u)+(b&255u);}
static u16 source_word(const AvpNativeCrySurface *s,size_t i){if(avp_native_cry_valid(s,i)){exact_words++;return s->words[i];}fallback_words++;return inverse(s->rgb[i]);}
static void run(unsigned w,unsigned h,u16 mode,u16 ink,int full,int mixed){
    size_t n=(size_t)w*h;u32 *rgb=malloc(4*n),*out=malloc(4*(n+2));u16 *word=malloc(2*n);u8 *valid=malloc(avp_native_cry_valid_bytes(n));assert(rgb&&out&&word&&valid);
    AvpNativeCrySurface s={rgb,word,valid,n};avp_native_cry_begin(&s);
    for(size_t i=0;i<n;i++){u16 a=(u16)i;rgb[i]=(u32)((i*7919u+17u)&0xffffffu);if(!mixed||i%3){avp_native_cry_store(&s,i,a);avp_native_cry_rmw(&s,i,ink,q,sizeof q,0);assert(word[i]==blend(a,ink));}}
    out[0]=out[n+1]=0xdeadbeefu;assert(avp_native_vmode_present(&s,w,h,mode,full,q,sizeof q,out+1,n));assert(out[0]==0xdeadbeefu&&out[n+1]==0xdeadbeefu);
    unsigned m=mode&6u;int f=full&&w>320;
    for(size_t i=0;i<n;i++){
        unsigned x=(unsigned)(i%w);size_t row=i-x;u32 want,old;
        if(!m){want=avp_native_cry_valid(&s,i)?avp_native_cry_rgb(word[i]):rgb[i];normal++;}
        else{
            unsigned a=x,b=x;
            if(!f){unsigned j=(unsigned)((uint64_t)x*(m==6?320:160)/w);a=(unsigned)((uint64_t)(m==6?2*j+1:4*j+1)*w/640);b=m==6?a:(unsigned)((uint64_t)(4*j+3)*w/640);}
            else full_pixels++;
            u16 wa=source_word(&s,row+a),wb=m==2?source_word(&s,row+b):wa;
            want=m==6?rgb16(wa):rgb24(wa,wb);if(m==2)pairs++;
            u16 oa=inverse(avp_native_cry_get_rgb(&s,row+a)),ob=m==2?inverse(avp_native_cry_get_rgb(&s,row+b)):oa;
            old=m==6?rgb16(oa):rgb24(oa,ob);old_diffs+=old!=want;
        }
        assert(out[i+1]==want);assert(avp_native_cry_valid(&s,i)==(!mixed||i%3!=0));if(avp_native_cry_valid(&s,i))assert(word[i]==blend((u16)i,ink));pixels++;
    }
    assert(!avp_native_vmode_present(&s,w,h,0x0101,full,q,sizeof q,out+1,n));assert(!avp_native_vmode_present(&s,w,h,4,full,q,sizeof q,out+1,n));assert(!avp_native_vmode_present(&s,w,h,mode,full,q,sizeof q,out+1,n-1));
    free(rgb);free(out);free(word);free(valid);
}
int main(int argc,char **argv){
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);
    assert(!memcmp(rom+0x3fa650,"GZIP",4));z_stream z={0};z.next_in=rom+0x3fa658;z.avail_in=(u32)rom[0x3fa654]<<24|(u32)rom[0x3fa655]<<16|(u32)rom[0x3fa656]<<8|rom[0x3fa657];z.next_out=q;z.avail_out=sizeof q;assert(inflateInit2(&z,31)==Z_OK&&inflate(&z,Z_FINISH)==Z_STREAM_END&&z.total_out==sizeof q);inflateEnd(&z);
    z=(z_stream){0};z.next_in=rom+0xe840;z.avail_in=sizeof rom-0xe840;z.next_out=exe;z.avail_out=sizeof exe;assert(inflateInit2(&z,31)==Z_OK&&inflate(&z,Z_FINISH)==Z_STREAM_END&&z.total_out>=0x44dc);inflateEnd(&z);
    const u16 expect[5][2]={{0x06c7,0x9558},{0x0ec3,0x0cf8},{0x0ec3,0x8880},{0x06c7,0x26f8},{0x06c7,0x8880}};
    const unsigned sizes[][2]={{1,3},{159,7},{319,13},{320,228},{321,15},{853,31},{1920,1080},{2560,1440}};
    for(unsigned m=0;m<5;m++){u16 mode=be16(exe+0x44c8+4*m),ink=be16(exe+0x44ca+4*m);assert(mode==expect[m][0]&&ink==expect[m][1]);printf("retail mode %u VMODE=%04x X_FADE=%04x\n",m,mode,ink);for(unsigned j=0;j<sizeof sizes/sizeof sizes[0];j++)for(int full=0;full<2;full++)run(sizes[j][0],sizes[j][1],mode,ink,full,1);}
    /* All words without a modifier, both interpretations, including distinct
     * native black words that collapse to the same RGB. */
    run(65536,1,6,0,1,0);run(65536,1,2,0,1,0);run(320,228,0,0,0,1);run(2560,1440,0,0,1,1);
    printf("pixels=%" PRIu64 " native_word_reads=%" PRIu64 " fallback_reads=%" PRIu64 " normal=%" PRIu64 " rgb24_pixels=%" PRIu64 " full_resolution_pixels=%" PRIu64 " legacy_roundtrip_differences=%" PRIu64 "\n",pixels,exact_words,fallback_words,normal,pairs,full_pixels,old_diffs);return 0;
}
