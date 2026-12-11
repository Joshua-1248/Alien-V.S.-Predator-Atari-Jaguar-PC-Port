#include "pc/pc_hi_res_sprites.h"
#include "pc/pc_hi_res_textures.h"
#include "../../jaguar/avp_gpu/fp_replacement_cache_r564.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "pc_wide_hud_default_r851.h"

/* Separate from the 1 GiB world-texture ceiling. Sparse, independent files
 * cannot increase the budget by supplying 16384 individually valid PNGs. */
#define SPRITE_BUDGET ((size_t)512u*1024u*1024u)
/* Reserve three decoded images and their indexed compositor copies. */
#define WIDE_HUD_RESERVE (3u*427u*200u*8u)
static unsigned be16(const uint8_t *p) {return ((unsigned)p[0]<<8u)|p[1];}
static int parent_dir(char *path,size_t cap,const char *exe)
{
    const char *a,*b,*s;size_t n;
    if(!path||!exe||!cap)return 0;
    a=strrchr(exe,'/');b=strrchr(exe,'\\');s=a;
    if(b&&(!s||b>s))s=b;
    if(!s)return 0;
    n=(size_t)(s-exe);
    if(n==0u)n=1u;
    if(n+1u>=cap)return 0;
    memcpy(path,exe,n);path[n]=0;return 1;
}
static void free_image(AvpGpuRgbImage *p)
{
    if(!p)return;
    free(p->rgb);free(p->cry16);free(p->alpha);free(p);
}
void avp_pc_hi_res_sprites_destroy(AvpPcHiResSprites *p)
{
    if(!p)return;
    avp_fp_replacement_cache_destroy(p->images.fp_replacement_cache);
    for(unsigned id=0;id<AVP_HIRES_AAF_SHEETS;id++)
        for(unsigned f=0;f<AVP_HIRES_AAF_FRAMES;f++){
            free_image(p->images.props[id][f]);
            free_image(p->images.enemies[id][f]);
        }
    for(unsigned i=0;i<AVP_HIRES_FILES_COUNT;i++)free_image(p->images.weapons[i]);
    for(unsigned i=0;i<AVP_HIRES_HUD_COUNT;i++){
        free_image(p->images.hud[i]);free_image(p->images.wide_hud[i]);
        free(p->images.wide_hud_rgba[i]);
    }
    memset(p,0,sizeof(*p));
}
static int accept_image(AvpPcHiResSprites *p,AvpGpuRgbImage **dest,const char *filename,size_t budget)
{
    AvpGpuRgbImage *im;size_t bytes;
    FILE *file=fopen(filename,"rb");
    if(!file)return 0; /* Missing files in a partial pack are expected. */
    fclose(file);
    im=(AvpGpuRgbImage*)calloc(1u,sizeof(*im));
    if(!im)return 0;
    if(!avp_pc_hi_res_read_png(filename,im)||!im->alpha){
        fprintf(stderr,"Hi-res sprite: rejected %s (requires valid 8-bit RGBA PNG)\n",filename);
        free_image(im);return 0;
    }
    bytes=(size_t)im->width*(size_t)im->height*4u;
    if(p->decoded_bytes>budget || bytes>budget-p->decoded_bytes){
        fprintf(stderr,"Hi-res sprite: skipped %s (512 MiB decoded sprite budget)\n",filename);
        free_image(im);return 0;
    }
    p->decoded_bytes+=bytes;
    *dest=im;
    return 1;
}
unsigned avp_pc_hi_res_sprites_load(AvpPcHiResSprites *p,const char *exe,
                                   const uint8_t *const sheets[63],const size_t sizes[63])
{
    char root[4096],name[4200];unsigned loaded=0;
    if(!p)return 0;
    avp_pc_hi_res_sprites_destroy(p);
    if(!sheets||!sizes||!parent_dir(root,sizeof(root),exe))return 0;
    for(unsigned sheet=0;sheet<AVP_HIRES_AAF_SHEETS;sheet++){
        unsigned frames=0;
        if(sheets[sheet]&&sizes[sheet]>=4u)frames=be16(sheets[sheet]);
        if(frames>AVP_HIRES_AAF_FRAMES)frames=AVP_HIRES_AAF_FRAMES;
        if((size_t)frames*4u+4u>sizes[sheet])continue;
        for(unsigned f=0;f<frames;f++){
            if(snprintf(name,sizeof(name),"%s/hi_res_props/%02u_%03u.png",root,sheet,f)<(int)sizeof(name))
                if(accept_image(p,&p->images.props[sheet][f],name,SPRITE_BUDGET-WIDE_HUD_RESERVE)){
                    p->images.prop_count++;loaded++;
                }
            if(snprintf(name,sizeof(name),"%s/hi_res_enemies/%02u_%03u.png",root,sheet,f)<(int)sizeof(name))
                if(accept_image(p,&p->images.enemies[sheet][f],name,SPRITE_BUDGET-WIDE_HUD_RESERVE)){
                    p->images.enemy_count++;loaded++;
                }
        }
    }
    for(unsigned file=AVP_HIRES_FILES_FIRST;file<AVP_HIRES_FILES_FIRST+AVP_HIRES_FILES_COUNT;file++){
        if(snprintf(name,sizeof(name),"%s/hi_res_weapons/%u.png",root,file)<(int)sizeof(name))
            if(accept_image(p,&p->images.weapons[file-AVP_HIRES_FILES_FIRST],name,SPRITE_BUDGET-WIDE_HUD_RESERVE)){
                const AvpGpuRgbImage *im=p->images.weapons[file-AVP_HIRES_FILES_FIRST];
                fprintf(stderr,"Hi-res sprite: weapon FILES.DAT %u loaded (%dx%d RGBA)\n",
                        file,im->width,im->height);
                p->images.weapon_count++;loaded++;
            }
    }
    for(unsigned file=AVP_HIRES_HUD_FIRST;file<AVP_HIRES_HUD_FIRST+AVP_HIRES_HUD_COUNT;file++){
        if(snprintf(name,sizeof(name),"%s/hi_res_hud/%u.png",root,file)<(int)sizeof(name))
            if(accept_image(p,&p->images.hud[file-AVP_HIRES_HUD_FIRST],name,SPRITE_BUDGET-WIDE_HUD_RESERVE)){
                p->images.hud_count++;loaded++;
            }
    }
    if(p->images.weapon_count)
        p->images.fp_replacement_cache=(AvpFpReplacementCache*)calloc(1,sizeof(AvpFpReplacementCache));
    return loaded;
}

/* R851: built-in *default* art is only used if a user supplied widescreen
 * texture cannot be loaded. Never read from hi_res_hud: that is the native
 * (320-column) artwork and its alpha can conflict with the widescreen HUD. */
static AvpGpuRgbImage *avp_pc_wide_default_image_r851(unsigned sp)
{
    enum { W=427,H=200,PIXELS=W*H };
    if(sp>=3u)return NULL;
    uint8_t *rgba=(uint8_t*)malloc(PIXELS*4u);
    AvpGpuRgbImage *im=(AvpGpuRgbImage*)calloc(1u,sizeof(*im));
    if(!rgba||!im){free(rgba);free(im);return NULL;}
    uLongf bytes=PIXELS*4u;
    if(uncompress(rgba,&bytes,avp_wide_default_data_r851[sp],
                  (uLong)avp_wide_default_sizes_r851[sp])!=Z_OK || bytes!=PIXELS*4u){
        free(rgba);free(im);return NULL;
    }
    im->width=W;im->height=H;
    im->rgb=(uint8_t*)malloc(PIXELS*3u);
    im->alpha=(uint8_t*)malloc(PIXELS);
    if(!im->rgb||!im->alpha){free(rgba);free_image(im);return NULL;}
    for(unsigned i=0u;i<PIXELS;i++){
        memcpy(im->rgb+i*3u,rgba+i*4u,3u);
        im->alpha[i]=rgba[i*4u+3u];
    }
    free(rgba);return im;
}

/* R856: keep native 320x200 hi_res_hud/N.png completely separate.
 * Only explicit 427x200 widescreen replacements may override this art.
 * Use one size-validating loader for both resolution variants. */
static int wide_accept_png_r856(AvpPcHiResSprites *p,AvpGpuRgbImage **slot,
                               const char *filename)
{
    if(!accept_image(p,slot,filename,SPRITE_BUDGET-3u*427u*200u*4u))return 0;
    AvpGpuRgbImage *im=*slot;
    if(im->width==427&&im->height==200)return 1;
    fprintf(stderr,"Widescreen HUD: rejected %s (expected 427x200, got %dx%d)\n",
            filename,im->width,im->height);
    p->decoded_bytes-=(size_t)im->width*(size_t)im->height*4u;
    free_image(im);*slot=NULL;
    return 0;
}
/* Widescreen default artwork is loaded independently from the standard HUD.
 * Explicit _w variants are optional and obey the existing hi-res toggle. */
unsigned avp_pc_wide_hud_load_r850(AvpPcHiResSprites *p,const char *exe,
                                  const uint8_t hud_palette[3][32][3],int enable_hires_widescreen)
{
    char root[4096],name[4200];unsigned loaded=0;
    const int root_ok=parent_dir(root,sizeof(root),exe);
    if(!p||!hud_palette)return 0;
    for(unsigned sp=0;sp<3u;sp++){
        AvpGpuRgbImage *old=p->images.wide_hud[sp];
        if(old){p->decoded_bytes-=(size_t)old->width*(size_t)old->height*4u;free_image(old);}
        p->images.wide_hud[sp]=NULL;
        free(p->images.wide_hud_rgba[sp]);p->images.wide_hud_rgba[sp]=NULL;
        int external=0;
        if(root_ok){
            if(enable_hires_widescreen){
                if(snprintf(name,sizeof(name),"%s/hi_res_hud/%u_w.png",root,185u+sp)<(int)sizeof(name))
                    external=wide_accept_png_r856(p,&p->images.wide_hud[sp],name);
                if(!external&&snprintf(name,sizeof(name),"%s/hi_res_hud/widescreen/%u.png",root,185u+sp)<(int)sizeof(name))
                    external=wide_accept_png_r856(p,&p->images.wide_hud[sp],name);
            }
            if(!external&&snprintf(name,sizeof(name),"%s/widescreen/%u.png",root,185u+sp)<(int)sizeof(name))
                external=wide_accept_png_r856(p,&p->images.wide_hud[sp],name);
        }
        if(!external){
            if(p->decoded_bytes>SPRITE_BUDGET-427u*200u*4u)continue;
            AvpGpuRgbImage *im=avp_pc_wide_default_image_r851(sp);
            if(!im){fprintf(stderr,"Widescreen HUD: bundled default %u decode failed\n",185u+sp);continue;}
            p->images.wide_hud[sp]=im;p->decoded_bytes+=427u*200u*4u;
        }
        AvpGpuRgbImage *im=p->images.wide_hud[sp];
        uint32_t *rgba=malloc(427u*200u*sizeof(*rgba));
        if(!rgba){p->decoded_bytes-=(size_t)im->width*im->height*4u;
            free_image(im);p->images.wide_hud[sp]=NULL;continue;}
        /* R855: same original 32-color Jaguar HUD ink palette as the
         * standard HUD. The PNG supplies coverage and nearest palette
         * selection, never an independent RGB-to-CRY approximation. Cache
         * the index once, not 85,400 color conversions each frame. */
        for(unsigned i=0;i<427u*200u;i++){
            const unsigned a=im->alpha[i];
            if(!a){rgba[i]=0u;continue;}
            unsigned best=0u,error=~0u;
            for(unsigned k=0;k<32u;k++){
                int dr=(int)im->rgb[3u*i]-(int)hud_palette[sp][k][0];
                int dg=(int)im->rgb[3u*i+1u]-(int)hud_palette[sp][k][1];
                int db=(int)im->rgb[3u*i+2u]-(int)hud_palette[sp][k][2];
                unsigned e=(unsigned)(dr*dr+dg*dg+db*db);
                if(e<error){error=e;best=k;}
            }
            rgba[i]=(a<<24u)|(best+1u);
        }
        p->images.wide_hud_rgba[sp]=rgba;
        fprintf(stderr,"Widescreen HUD: %s %u (427x200 RGBA, species %u)\n",
                external?"external artwork":"bundled default",185u+sp,sp);
        loaded++;
    }
    return loaded;
}
