#include "../native_cry_compositor.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <zlib.h>
static u8 rom[4194304],q[131072];
static u32 pixels[65536],lut[65536];
static u16 words[65536];static u8 valid[8192];
static unsigned be32(const u8*p){return (u32)p[0]<<24|(u32)p[1]<<16|(u32)p[2]<<8|p[3];}
static int sat(int x,int m){return x<0?0:x>m?m:x;}
static int sign(unsigned x,unsigned mid){return x>=mid?(int)x-(int)(mid*2u):(int)x;}
static u16 ref(u16 a,u16 b){return (u16)((sat((a>>12)+sign(b>>12,8),15)<<12)|(sat(((a>>8)&15)+sign((b>>8)&15,8),15)<<8)|sat((a&255)+sign(b&255,128),255));}
static u32 rng=0x12345678u;
static u32 next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(int argc,char **argv){
 assert(argc==2);FILE*f=fopen(argv[1],"rb");assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);
 assert(!memcmp(rom+0x3fa650,"GZIP",4));z_stream z={0};z.next_in=rom+0x3fa658;z.avail_in=be32(rom+0x3fa654);z.next_out=q;z.avail_out=sizeof q;
 assert(inflateInit2(&z,31)==Z_OK&&inflate(&z,Z_FINISH)==Z_STREAM_END&&z.total_out==sizeof q);inflateEnd(&z);
 AvpNativeCrySurface s={pixels,words,valid,65536};avp_native_cry_begin(&s);
 for(unsigned a=0;a<65536;a++){u8 r,g,b;avp_jaguar_cry16_to_rgb((u16)a,&r,&g,&b);lut[a]=(u32)r<<16|(u32)g<<8|b;}
 uint64_t blends=0,layered=0,fallback=0;
 for(unsigned sp=0;sp<3;sp++){
   unsigned off=0x387800+sp*72;assert(!memcmp(rom+off,"NONE",4)&&be32(rom+off+4)==64);
   u16 pal[32],ink[32];for(unsigned i=0;i<32;i++)pal[i]=(u16)((rom[off+8+2*i]<<8)|rom[off+9+2*i]);
   avp_jaguar_build_hud_rmw_palette(pal,64,ink);
   for(unsigned k=1;k<32;k++){
     for(unsigned a=0;a<65536;a++){avp_native_cry_store(&s,a,(u16)a);assert(avp_native_cry_object_pixel(&s,a,(u16)k,ink,1,1,q,sizeof q,0));assert(avp_native_cry_valid(&s,a)&&words[a]==ref((u16)a,ink[k]));blends++;}
     avp_native_cry_publish(&s);
     for(unsigned a=0;a<65536;a++)assert(pixels[a]==lut[ref((u16)a,ink[k])]);
   }
   /* Repeated overlapping palette and direct-word operations. Logical zero
    * may be transparent, even when palette[0] is nonzero. Nonzero indices
    * resolving to zero still cover and can replace a prior native word. */
   pal[0]=0xabcd;pal[1]=0;
   for(unsigned a=0;a<65536;a++){
     u16 expected=(u16)next();avp_native_cry_store(&s,a,expected);
     for(unsigned n=0;n<16;n++){
       unsigned flags=next(),raw=next()&31u;int trans=flags&1,rmw=flags&2,indexed=flags&4;
       if(!indexed)raw=(u16)next();
       int covers=!(trans&&!raw);u16 v=indexed?pal[raw]:(u16)raw;
       assert(avp_native_cry_object_pixel(&s,a,(u16)raw,indexed?pal:NULL,trans,rmw,q,sizeof q,0)==covers);
       if(covers)expected=rmw?ref(expected,v):v;
       assert(avp_native_cry_valid(&s,a)&&words[a]==expected&&avp_native_cry_get_rgb(&s,a)==lut[expected]);layered++;
     }
   }
   /* An exact word survives publication; RGB replacement must invalidate it.
    * A subsequent blend must not reuse stale chroma even for equal RGB. */
   avp_native_cry_publish(&s);
   for(unsigned a=0;a<65536;a++){
     u32 bg=pixels[a];u16 v=(u16)next();int fixed=(int)(a&1u);
     if(a&2u){avp_native_cry_store_rgb(&s,a,bg);}else{pixels[a]=bg;avp_native_cry_invalidate(&s,a,1);}
     assert(!avp_native_cry_valid(&s,a));avp_native_cry_rmw(&s,a,v,q,sizeof q,fixed);
     u32 want=fixed?avp_jaguar_rmw_fixed_hue_xrgb8888(bg,v,q,sizeof q):avp_jaguar_rmw_xrgb8888(bg,v,q,sizeof q);
     assert(!avp_native_cry_valid(&s,a)&&pixels[a]==want);fallback++;
     avp_native_cry_store(&s,a,v);assert(avp_native_cry_valid(&s,a));
   }
 }
 /* Different CRY chroma at zero intensity must survive an identical black
  * presentation; a subsequent brightness ink exposes the difference. */
 avp_native_cry_store(&s,0,0x0000);avp_native_cry_store(&s,1,0x8800);avp_native_cry_publish(&s);assert(pixels[0]==pixels[1]);
 avp_native_cry_rmw(&s,0,0x007f,q,sizeof q,0);avp_native_cry_rmw(&s,1,0x007f,q,sizeof q,0);assert(words[0]==0x007f&&words[1]==0x887f);assert(avp_native_cry_get_rgb(&s,0)!=avp_native_cry_get_rgb(&s,1));
 /* fixed hue invalidates exact provenance, absent QCONV is a no-op. */
 avp_native_cry_store(&s,2,0xabba);avp_native_cry_rmw(&s,2,0x1122,NULL,0,1);assert(avp_native_cry_valid(&s,2)&&words[2]==0xabba);
 u32 bg=lut[0xabba];avp_native_cry_rmw(&s,2,0x1122,q,sizeof q,1);assert(!avp_native_cry_valid(&s,2)&&pixels[2]==avp_jaguar_rmw_fixed_hue_xrgb8888(bg,0x1122,q,sizeof q));
 /* Partial validity byte and clipped invalidation. */
 AvpNativeCrySurface tail={pixels,words,valid,9};avp_native_cry_begin(&tail);for(size_t i=0;i<9;i++)avp_native_cry_store(&tail,i,(u16)i);avp_native_cry_publish(&tail);avp_native_cry_invalidate(&tail,7,SIZE_MAX);assert(avp_native_cry_valid(&tail,6)&&!avp_native_cry_valid(&tail,7)&&!avp_native_cry_valid(&tail,8));avp_native_cry_invalidate(&tail,SIZE_MAX,2);
 printf("PASS exact retail palette blends=%" PRIu64 " layered operations=%" PRIu64 " RGB fallback comparisons=%" PRIu64 "\n",blends,layered,fallback);
 printf("native 320x228 word bytes=%zu validity bytes=%zu total=%zu\n",(size_t)320*228*2,avp_native_cry_valid_bytes(320*228),(size_t)320*228*2+avp_native_cry_valid_bytes(320*228));return 0;
}
