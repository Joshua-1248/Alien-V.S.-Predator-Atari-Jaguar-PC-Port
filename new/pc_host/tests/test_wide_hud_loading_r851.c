#define _GNU_SOURCE
#include "pc/pc_hi_res_sprites.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <zlib.h>

static void chunk(FILE *f, const char *tag,const unsigned char *data,size_t n)
{
    unsigned char b[4];uint32_t length=(uint32_t)n;
    for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(length>>(24u-8u*i));
    assert(fwrite(b,1,4,f)==4);assert(fwrite(tag,1,4,f)==4);
    if(n)assert(fwrite(data,1,n,f)==n);
    uint32_t crc=crc32(0L,Z_NULL,0);crc=crc32(crc,(const Bytef *)tag,4);
    if(n)crc=crc32(crc,data,(uInt)n);
    for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(crc>>(24u-8u*i));
    assert(fwrite(b,1,4,f)==4);
}
static void png_write_rgba(const char *filename,unsigned width,unsigned height,
                           unsigned char r,unsigned char g,unsigned char b,unsigned char a)
{
    const size_t row=(size_t)width*4u+1u,n=row*height;
    unsigned char *raw=calloc(n,1);assert(raw);
    for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++){
        size_t p=(size_t)y*row+1u+4u*x;
        raw[p]=r;raw[p+1u]=g;raw[p+2u]=b;raw[p+3u]=a;
    }
    uLongf bound=compressBound(n);unsigned char *packed=malloc(bound);assert(packed);
    assert(compress2(packed,&bound,raw,n,9)==Z_OK);
    unsigned char ihdr[13]={0};ihdr[0]=(unsigned char)(width>>24);ihdr[1]=(unsigned char)(width>>16);
    ihdr[2]=(unsigned char)(width>>8);ihdr[3]=(unsigned char)width;
    ihdr[4]=(unsigned char)(height>>24);ihdr[5]=(unsigned char)(height>>16);
    ihdr[6]=(unsigned char)(height>>8);ihdr[7]=(unsigned char)height;
    ihdr[8]=8;ihdr[9]=6;
    static const unsigned char sig[8]={137,80,78,71,13,10,26,10};
    FILE *f=fopen(filename,"wb");assert(f);
    assert(fwrite(sig,1,8,f)==8);chunk(f,"IHDR",ihdr,13);chunk(f,"IDAT",packed,bound);chunk(f,"IEND",NULL,0);
    assert(fclose(f)==0);free(packed);free(raw);
}
static void png_write(const char *filename,unsigned width,unsigned height)
{
    png_write_rgba(filename,width,height,0xaau,0u,0x77u,0xfeu);
}
static void ready(AvpPcHiResSprites *p)
{
    for(unsigned i=0;i<3;i++){
        assert(p->images.wide_hud[i]);
        assert(p->images.wide_hud[i]->width==427);
        assert(p->images.wide_hud[i]->height==200);
        assert(p->images.wide_hud_rgba[i]);
    }
}
int main(void)
{
    char dir[]="/tmp/avp_wide_r851_XXXXXX";assert(mkdtemp(dir));
    char exe[512],folder[512],file[512];
    assert(snprintf(exe,sizeof(exe),"%s/avp_pc",dir)<(int)sizeof(exe));
    assert(snprintf(folder,sizeof(folder),"%s/widescreen",dir)<(int)sizeof(folder));
    assert(snprintf(file,sizeof(file),"%s/185.png",folder)<(int)sizeof(file));
    AvpPcHiResSprites *p=calloc(1,sizeof(*p));assert(p);
    uint8_t palette[3][32][3]={{{0}}};
    for(unsigned sp=0;sp<3u;sp++){palette[sp][5][0]=0xaau;palette[sp][5][2]=0x77u;}
    /* A binary copied without widescreen assets must still draw a valid HUD. */
    assert(avp_pc_wide_hud_load_r850(p,exe,palette,0)==3u);ready(p);
    uint32_t original=p->images.wide_hud_rgba[0][0];
    assert(mkdir(folder,0700)==0);
    png_write(file,1,1); /* Wrong dimensions must revert to default. */
    assert(avp_pc_wide_hud_load_r850(p,exe,palette,0)==3u);ready(p);
    assert(p->images.wide_hud_rgba[0][0]==original);
    png_write(file,427,200); /* A custom correct external HUD must win. */
    assert(avp_pc_wide_hud_load_r850(p,exe,palette,0)==3u);ready(p);
    assert(p->images.wide_hud_rgba[0][0]==0xfe000006u);
    assert(p->images.wide_hud_rgba[1][0]!=0xfe000006u);
    /* A 320-column hi_res_hud/185.png must NEVER be used for widescreen.
     * A specifically named 427-column 185_w.png has priority only with
     * the existing high-resolution texture toggle enabled. */
    char hd_folder[512],hd_file[512],native_file[512];
    assert(snprintf(hd_folder,sizeof(hd_folder),"%s/hi_res_hud",dir)<(int)sizeof(hd_folder));
    assert(mkdir(hd_folder,0700)==0);
    assert(snprintf(hd_file,sizeof(hd_file),"%s/185_w.png",hd_folder)<(int)sizeof(hd_file));
    assert(snprintf(native_file,sizeof(native_file),"%s/185.png",hd_folder)<(int)sizeof(native_file));
    png_write(native_file,320,200);
    assert(avp_pc_wide_hud_load_r850(p,exe,palette,1)==3u);ready(p);
    assert(p->images.wide_hud_rgba[0][0]==0xfe000006u);
    png_write_rgba(hd_file,427,200,0x21u,0x63u,0x16u,0xbcu);
    palette[0][7][0]=0x21u;palette[0][7][1]=0x63u;palette[0][7][2]=0x16u;
    assert(avp_pc_wide_hud_load_r850(p,exe,palette,0)==3u);ready(p);
    assert(p->images.wide_hud_rgba[0][0]==0xfe000006u); /* toggle off */
    assert(avp_pc_wide_hud_load_r850(p,exe,palette,1)==3u);ready(p);
    assert(p->images.wide_hud_rgba[0][0]==0xbc000008u); /* HD priority */
    png_write_rgba(hd_file,320,200,0x21u,0x63u,0x16u,0xbcu);
    assert(avp_pc_wide_hud_load_r850(p,exe,palette,1)==3u);ready(p);
    assert(p->images.wide_hud_rgba[0][0]==0xfe000006u); /* invalid HD fallback */
    avp_pc_hi_res_sprites_destroy(p);free(p);
    assert(unlink(hd_file)==0);assert(unlink(native_file)==0);
    assert(rmdir(hd_folder)==0);
    assert(unlink(file)==0);assert(rmdir(folder)==0);assert(rmdir(dir)==0);
    puts("PASS: R856 bundled/default/high-resolution 427x200 HUD precedence, 320x200 isolation, malformed fallback");
    return 0;
}
