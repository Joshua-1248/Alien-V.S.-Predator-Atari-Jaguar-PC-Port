#include "../native_cry_hud.h"
#include "jaguar/avp_resources.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <limits.h>
#include <zlib.h>
static u8 q[131072];
static uint64_t checks,covered,blends,overlaps,fallbacks;
static unsigned be32(const u8 *p){return (u32)p[0]<<24|(u32)p[1]<<16|(u32)p[2]<<8|p[3];}
static int sat(int x,int hi){return x<0?0:x>hi?hi:x;}
static int sign(unsigned x,unsigned mid){return x>=mid?(int)x-(int)(2*mid):(int)x;}
static u16 ref(u16 a,u16 b){return (u16)((sat((a>>12)+sign(b>>12,8),15)<<12)|(sat(((a>>8)&15)+sign((b>>8)&15,8),15)<<8)|sat((a&255)+sign(b&255,128),255));}
static u32 rgbword(u16 v){u8 r,g,b;avp_jaguar_cry16_to_rgb(v,&r,&g,&b);return (u32)r<<16|(u32)g<<8|b;}
static const char *texts[]={"WARNING","SELF DESTRUCT","00:15"};
static int glyph(char c){return c>='A'&&c<='Z'?c-'A':c>='0'&&c<='9'?27+c-'0':c==':'?37:-1;}
static int font_bit(const u8 *font,unsigned x,unsigned y){return !!(font[y*64+x/8]&(128u>>(x%8)));}
static int ref_message(const u8 *font,unsigned l,int x,int y,const AvpNativeHudBits *a){
    int dx=x-a->x,dy=y-a->y;
    if(dx<0||dy<0||(unsigned)dx>=a->width||(unsigned)dy>=a->height)return 0;
    unsigned k=(unsigned)dx/13,off=(unsigned)dx%13;
    if(k>=strlen(texts[l])||off==12)return 0;
    int g=glyph(texts[l][k]);return g>=0&&font_bit(font,(unsigned)g*13+off,(unsigned)dy);
}
static void test(const u8 *bitmap,const u16 *pal,const u8 *font,unsigned sp,unsigned w,unsigned h,unsigned mask,int brightness,int fixed,int mixed,int shifted){
    const size_t n=(size_t)w*h;u32 *rgb=malloc(n*4);u16 *words=malloc(n*2);u8 *valid=malloc((n+7)/8),*cov=calloc(n,1);assert(rgb&&words&&valid&&cov);
    AvpNativeCrySurface s={rgb,words,valid,n};avp_native_cry_begin(&s);
    for(size_t i=0;i<n;i++){words[i]=(u16)(i*31u+0x8000u);rgb[i]=(u32)(i*7919u)&0xffffffu;if(!mixed||i%3)avp_native_cry_store(&s,i,words[i]);}
    u16 ink[32];avp_jaguar_build_hud_rmw_palette(pal,brightness,ink);
    for(unsigned k=0;k<32;k++){
        unsigned p=pal[k]^0x8880u;u16 want=(!k||brightness<=-96)?0:(u16)((p&0xff00u)|sat(sign(p&255,128)+brightness,127));assert(ink[k]==want);
    }
    if(brightness==64)assert(ink[17]==(sp==0?0xf37f:sp==1?0xff7f:0x327f));
    u8 bits[3][19*24]={{0}};AvpNativeHudBits lines[3];
    for(unsigned l=0;l<3;l++){
        lines[l]=(AvpNativeHudBits){bits[l],sizeof bits[l],24,192,19,(sp?70:64)+(shifted?(l==0?-83:l==1?178:0):0),64+(int)l*23};
        for(unsigned k=0;texts[l][k];k++){int g=glyph(texts[l][k]);if(g<0)continue;for(unsigned y=0;y<19;y++)for(unsigned x=0;x<12;x++)if(font_bit(font,(unsigned)g*13+x,y)){unsigned dx=k*13+x;bits[l][y*24+dx/8]|=(u8)(128u>>(dx%8));}}
    }
    u32 ctrl=0,solid_rgb=sp==0?0x00ff00:sp==1?0xb860ff:0xffff00;
    for(unsigned l=0;l<3;l++)if(mask&(1u<<l))ctrl|=(0x31u+l)<<(16-8*l);
    size_t got=avp_native_hud_bitmap(&s,w,h,bitmap,64000,ink,q,sizeof q,fixed,cov);
    got+=avp_native_hud_messages(&s,w,h,lines,ctrl,ink[17],q,sizeof q,fixed,solid_rgb,cov);
    size_t expected_writes=0;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
        size_t i=(size_t)y*w+x;int nx=(int)((uint64_t)x*320/w),ny=(int)((uint64_t)y*228/h);
        u16 word=(u16)(i*31u+0x8000u);u32 bg=(u32)(i*7919u)&0xffffffu;int v=!mixed||i%3;unsigned hits=0;
        unsigned pi=ny>=14&&ny<214?bitmap[(ny-14)*320+nx]:0;
        if(pi>=224){u16 z=ink[pi-224];hits++;if(z){if(v&&!fixed){word=ref(word,z);blends++;}else{if(v)bg=rgbword(word);bg=fixed?avp_jaguar_rmw_fixed_hue_xrgb8888(bg,z,q,sizeof q):avp_jaguar_rmw_xrgb8888(bg,z,q,sizeof q);v=0;fallbacks++;}}}
        for(unsigned l=0;l<3;l++)if((mask&(1u<<l))&&ref_message(font,l,nx,ny,&lines[l])){
            hits++;if(fixed){bg=solid_rgb;v=0;}else if(ink[17]){if(v){word=ref(word,ink[17]);blends++;}else{bg=avp_jaguar_rmw_xrgb8888(bg,ink[17],q,sizeof q);fallbacks++;}}
        }
        assert(avp_native_cry_valid(&s,i)==v);if(v)assert(words[i]==word);
        assert(avp_native_cry_get_rgb(&s,i)==(v?rgbword(word):bg));assert(cov[i]==(hits!=0));checks++;covered+=hits!=0;overlaps+=hits>1;expected_writes+=hits;
    }
    assert(got==expected_writes);avp_native_cry_publish(&s);
    for(size_t i=0;i<n;i++)if(avp_native_cry_valid(&s,i))assert(rgb[i]==rgbword(words[i]));
    free(rgb);free(words);free(valid);free(cov);
}
static void synthetic(void){
    u32 rgb[1]={0};u16 words[1]={0x1234},ink[32]={0};u8 valid=1,cov=0,bitmap[64000]={0};AvpNativeCrySurface s={rgb,words,&valid,1};
    bitmap[100*320]=224; /* 1x1 samples y=0, so use a packed message for zero ink coverage. */
    u8 b=128;AvpNativeHudBits a={&b,1,1,1,1,0,0};
    assert(avp_native_hud_message(&s,1,1,&a,0,q,sizeof q,0,0,&cov)==1&&cov&&words[0]==0x1234&&valid==1);
    cov=0;b=0;assert(!avp_native_hud_message(&s,1,1,&a,0x007f,q,sizeof q,0,0,&cov)&&!cov);
    b=128;a.x=INT_MIN;assert(!avp_native_hud_message(&s,1,1,&a,0x007f,q,sizeof q,0,0,&cov));
    a.x=INT_MAX;assert(!avp_native_hud_message(&s,1,1,&a,0x007f,q,sizeof q,0,0,&cov));
    a.x=0;a.stride=0;assert(!avp_native_hud_message(&s,1,1,&a,0x007f,q,sizeof q,0,0,&cov));
    assert(!avp_native_hud_bitmap(&s,1,1,bitmap,63999,ink,q,sizeof q,0,&cov));
}
int main(int argc,char **argv){
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);AvpRomImage rom={0};rom.size=4194304;rom.data=malloc(rom.size);assert(rom.data&&fread(rom.data,1,rom.size,f)==rom.size&&fgetc(f)==EOF);fclose(f);
    const u8 *r=rom.data;assert(!memcmp(r+0x3fa650,"GZIP",4));z_stream z={0};z.next_in=rom.data+0x3fa658;z.avail_in=be32(r+0x3fa654);z.next_out=q;z.avail_out=sizeof q;assert(inflateInit2(&z,31)==Z_OK&&inflate(&z,Z_FINISH)==Z_STREAM_END&&z.total_out==sizeof q);inflateEnd(&z);
    unsigned hp=be32(r+0x15c34)-0x800000u,np=be32(r+0x15c38)-0x800000u;assert(hp<np&&np<=rom.size&&np-hp>=64*19);const u8 *font=r+hp;
    uint64_t source=0,opaque=0;
    for(unsigned sp=0;sp<3;sp++){
        u8 *bitmap,*p;size_t n,pn;char tag[5];assert(avp_resources_decode_file(&rom,185+sp,tag,&bitmap,&n)&&n==64000);assert(avp_resources_decode_file(&rom,201+sp,tag,&p,&pn)&&pn==64);
        u16 pal[32];for(unsigned k=0;k<32;k++)pal[k]=(u16)(p[2*k]*256u+p[2*k+1]);free(p);
        for(size_t i=0;i<n;i++){assert(!bitmap[i]||bitmap[i]>=224);source++;opaque+=bitmap[i]!=0;}
        for(unsigned mask=0;mask<8;mask++)test(bitmap,pal,font,sp,320,228,mask,64,0,0,0);
        const int brightness[]={-96,-95,-32,0,64,127};for(unsigned j=0;j<6;j++)test(bitmap,pal,font,sp,853,607,7,brightness[j],j%2,1,1);
        test(bitmap,pal,font,sp,1920,1080,5,64,0,1,0);test(bitmap,pal,font,sp,2560,1440,7,64,0,0,0);
        /* Final bitmap editing is done before the OP pass: replace and clear cells. */
        for(unsigned y=50;y<90;y++)for(unsigned x=60;x<150;x++)bitmap[y*320+x]=(x&1)?241:0;
        test(bitmap,pal,font,sp,320,228,7,64,0,0,0);free(bitmap);
    }
    synthetic();free(rom.data);
    printf("source_hud_pixels=%"PRIu64" nonzero_indices=%"PRIu64"\n",source,opaque);
    printf("framebuffer_checks=%"PRIu64" covered_pixels=%"PRIu64" native_blends=%"PRIu64" overlapping_pixels=%"PRIu64" fallback_blends=%"PRIu64"\n",checks,covered,blends,overlaps,fallbacks);
    puts("PASS: three retail brushes and palettes, real glyphs, eight line masks, brightness, clipping, fixed hue, mixed provenance and final bitmap cell ownership");return 0;
}
