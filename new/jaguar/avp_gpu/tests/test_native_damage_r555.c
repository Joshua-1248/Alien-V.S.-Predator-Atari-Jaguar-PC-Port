#include "../native_cry_damage.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <zlib.h>
static u8 q[131072], rom[4194304],valid[8192];
static u32 rgb[65536];static u16 words[65536];
static AvpNativeCrySurface s={rgb,words,valid,65536};
static uint64_t exact,smoothed,fallback,hud,clut;
static int sat(int x,int hi){return x<0?0:x>hi?hi:x;}
static int sx(unsigned x,unsigned half){return x>=half?(int)x-(int)(2*half):(int)x;}
static u16 ref(u16 a,u16 b){return (u16)((sat((a>>12)+sx(b>>12,8),15)<<12)|(sat(((a>>8)&15)+sx((b>>8)&15,8),15)<<8)|sat((a&255)+sx(b&255,128),255));}
static u32 mix(u32 a,u32 z,unsigned w){u32 result=0;for(unsigned sh=0;sh<24;sh+=8)result|=(((((a>>sh)&255)*(256-w)+((z>>sh)&255)*w+128)/256)&255)<<sh;return result;}
static void run(AvpDamagePresentationBlend b,int mixed){
    avp_native_cry_begin(&s);
    for(unsigned i=0;i<65536;i++){rgb[i]=(i*7919u)&0xffffffu;if(!mixed||i%3)avp_native_cry_store(&s,i,(u16)i);}
    assert(avp_native_damage_span(&s,0,s.count,b,q,sizeof q));
    for(unsigned i=0;i<65536;i++){
        int was=!mixed||i%3;
        if(was){
            u16 a=ref(i,b.previous),z=ref(i,b.current);int v=b.weight==0||b.weight==256||a==z;u16 w=b.weight==0?a:z;
            assert(avp_native_cry_valid(&s,i)==v);
            if(v){assert(words[i]==w);exact++;}else{assert(rgb[i]==mix(avp_native_cry_rgb(a),avp_native_cry_rgb(z),b.weight));smoothed++;}
            /* Subsequent HUD ink is applied to the modified scene word, not
             * the original scene, and not to a twice-converted RGB value. */
            if(v){avp_native_cry_rmw(&s,i,0xf37f,q,sizeof q,0);assert(words[i]==ref(w,0xf37f));hud++;}
        }else{assert(!avp_native_cry_valid(&s,i));assert(rgb[i]==avp_damage_blend_pixel((i*7919u)&0xffffffu,b,q,sizeof q));fallback++;}
    }
}
static size_t find(const u8 *p,size_t n,const u8 *needle,size_t len){for(size_t i=0;i+len<=n;i++)if(!memcmp(p+i,needle,len))return i;return n;}
int main(int argc,char **argv){
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);
    assert(!memcmp(rom+0x3fa650,"GZIP",4));z_stream zs={0};zs.next_in=rom+0x3fa658;zs.avail_in=(u32)rom[0x3fa654]<<24|(u32)rom[0x3fa655]<<16|(u32)rom[0x3fa656]<<8|rom[0x3fa657];zs.next_out=q;zs.avail_out=sizeof q;assert(inflateInit2(&zs,31)==Z_OK&&inflate(&zs,Z_FINISH)==Z_STREAM_END&&zs.total_out==sizeof q);inflateEnd(&zs);
    /* Source-preserved ramps; scan the decompressed retail RDB.DTA
     * to independently confirm that all three exact byte sequences exist. */
    const u16 ramp[3][16]={{0x8780,0x8784,0x9688,0x968c,0xa590,0xa594,0xb498,0xb49c,0xc3a0,0xc3a4,0xd2a8,0xd2ac,0xe1b0,0xe1b4,0xf0b8,0xf0bc},{0x7780,0x7784,0x7688,0x768c,0x6590,0x6594,0x6498,0x649c,0x53a0,0x53a4,0x52a8,0x52ac,0x41b0,0x41b4,0x40b8,0x40bc},{0x8980,0x8988,0x9a90,0x9a98,0x9ba0,0x9ba8,0xacb0,0xacb8,0xadc0,0xadc8,0xbed0,0xbed8,0xbfe0,0xbfe8,0xcff0,0xcff8}};
    static u8 exe[131072];zs=(z_stream){0};zs.next_in=rom+0xe840;zs.avail_in=sizeof rom-0xe840;zs.next_out=exe;zs.avail_out=sizeof exe;assert(inflateInit2(&zs,31)==Z_OK&&inflate(&zs,Z_FINISH)==Z_STREAM_END);size_t en=zs.total_out;inflateEnd(&zs);
    const u16 extras[]={0x8880,0x9558,0x0cf8,0x26f8,0xf180};
    for(unsigned sp=0;sp<3;sp++){
        u8 bytes[32];for(unsigned k=0;k<16;k++){bytes[2*k]=ramp[sp][k]>>8;bytes[2*k+1]=ramp[sp][k];}
        size_t off=find(exe,en,bytes,sizeof bytes);assert(off<en);printf("retail pain ramp %u RDB offset=%zx\n",sp,off);
        for(unsigned k=0;k<16;k++)for(unsigned e=0;e<sizeof extras/sizeof extras[0];e++){
            for(int fade=-128;fade<=256;fade++){u16 want=(u16)(((ramp[sp][k]&0xff00u)|sat((ramp[sp][k]&255)-fade,255))^extras[e]);assert(avp_jaguar_game_clut(ramp[sp][k],extras[e],(s16)fade)==want);clut++;}
            u16 ink=avp_jaguar_game_clut(ramp[sp][k],extras[e],0);run((AvpDamagePresentationBlend){ink,ink,256},0);
        }
        for(unsigned k=1;k<16;k+=3){u16 a=avp_jaguar_game_clut(ramp[sp][k-1],0x8880,0),b=avp_jaguar_game_clut(ramp[sp][k],0x8880,0);for(unsigned w=0;w<=256;w+=64)run((AvpDamagePresentationBlend){a,b,w},1);}
    }
    run((AvpDamagePresentationBlend){0,0,256},1);run((AvpDamagePresentationBlend){0,0x783c,128},1);
    avp_native_cry_begin(&s);for(unsigned i=0;i<8;i++)avp_native_cry_store(&s,i,0x8880);assert(avp_native_damage_span(&s,2,3,(AvpDamagePresentationBlend){0,0x1001,256},q,sizeof q));for(unsigned i=0;i<8;i++)assert(words[i]==(i>=2&&i<5?0x9881:0x8880));assert(!avp_native_damage_span(&s,65535,2,(AvpDamagePresentationBlend){0,1,256},q,sizeof q));assert(!avp_native_damage_span(&s,0,1,(AvpDamagePresentationBlend){0,1,257},q,sizeof q));
    printf("CLUT checks=%" PRIu64 " native endpoint=%" PRIu64 " smooth RGB=%" PRIu64 " fallback=%" PRIu64 " post-damage HUD=%" PRIu64 "\n",clut,exact,smoothed,fallback,hud);return 0;
}
