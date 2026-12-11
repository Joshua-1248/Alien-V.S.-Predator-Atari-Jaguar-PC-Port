#ifndef AVP_PC_HI_RES_MENU_R872_H
#define AVP_PC_HI_RES_MENU_R872_H
#include "pc/pc_hi_res_textures.h"
#include "jaguar/avp_gpu/frontend_renderer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* One sparse pack, loaded once, never resampled into the native framebuffer.
 * Individual files with incompatible aspect or transparency fall back. */
typedef struct AvpPcMenuR872 {
    AvpGpuRgbImage image[35]; /* 205..239; 239 is settled title composite */
    unsigned file[10][9];
    unsigned loaded,attempted;
    AvpMenuCaptureR872 capture;
} AvpPcMenuR872;
static void avp_pc_menu_destroy_r872(AvpPcMenuR872 *m){
    for(unsigned i=0;i<35u;i++)avp_gpu_free_rgb_image(&m->image[i]);
}
static void avp_pc_menu_load_r872(AvpPcMenuR872 *m,const char *exe){
    if(m->attempted)return;
    m->attempted=1;
    const char *enabled=getenv("AVP_HI_RES_MENU");
    if(enabled&&!strcmp(enabled,"0"))return;
    if(!exe||!*exe)return;
    const char *slash=strrchr(exe,'/'),*back=strrchr(exe,'\\');
    if(back&&(!slash||back>slash))slash=back;
    if(!slash)return;
    size_t base=(size_t)(slash-exe),bytes=0;char path[4160];
    if(base>4095u)return;
    for(unsigned id=205;id<=239;id++){
        /* Native logo animation, fonts and credits are not replacements yet. */
        if(id==205||id==207||id==208||(id>=232&&id<=238))continue;
        int n=id==239?snprintf(path,sizeof path,"%.*s/hi_res_menu/title_menu.png",(int)base,exe):
                      snprintf(path,sizeof path,"%.*s/hi_res_menu/%03u.png",(int)base,exe,id);
        if(n<0||(size_t)n>=sizeof path)continue;
        AvpGpuRgbImage im={0};if(!avp_pc_hi_res_read_png(path,&im))continue;
        const size_t pixels=(size_t)im.width*(size_t)im.height;
        /* All supported cards/stills are 4:3. Reject malformed aspect and
         * translucent art (the underlying cards are opaque retail objects). */
        int opaque=1;if(im.alpha)for(size_t k=0;k<pixels;k++)if(im.alpha[k]!=255u){opaque=0;break;}
        if(!opaque||im.width*3!=im.height*4||pixels*4u>128u*1024u*1024u-bytes){avp_gpu_free_rgb_image(&im);continue;}
        bytes+=pixels*(im.alpha?4u:3u);m->image[id-205u]=im;m->loaded++;
    }
    if(m->loaded)fprintf(stderr,"[Hi-res menu R872] %u replacement images loaded\n",m->loaded);
}
static const AvpGpuRgbImage *avp_pc_menu_image_r872(const AvpPcMenuR872 *m,const AvpMenuLayerR872 *l){
    unsigned id=l->role==AVP_MENU_TITLE_R872?AVP_MENU_TITLE_R872:
        l->mode<10u&&l->role<9u?m->file[l->mode][l->role]:0u;
    return id>=205u&&id<=239u&&m->image[id-205u].rgb?&m->image[id-205u]:NULL;
}
/* Same letterboxed viewport as both existing presentation paths. Native text
 * coverage is recorded by the actual glyph writes, even if ink==background.
 * Frontmost card wins, including when that card has no replacement. */
static int avp_pc_menu_scale_r872(const AvpPcMenuR872 *m,const AvpJaguarFramebuffer *fb,
        uint32_t *dst,unsigned dw,unsigned dh,unsigned x0,unsigned y0,unsigned w,unsigned h){
    if(!m->loaded||!m->capture.count||!fb->pixels||fb->width!=320||fb->height!=254||!w||!h)return 0;
    const AvpGpuRgbImage *im[3]={0};int any=0;
    for(unsigned i=0;i<m->capture.count;i++){im[i]=avp_pc_menu_image_r872(m,&m->capture.layer[i]);any|=im[i]!=NULL;}
    if(!any)return 0;
    memset(dst,0,(size_t)dw*dh*sizeof *dst);
    for(unsigned y=0;y<h;y++){
        unsigned sy=14u+(unsigned)((uint64_t)y*240u/h);
        double py=14.0+(y+0.5)*240.0/h;
        uint32_t *row=dst+(size_t)(y+y0)*dw+x0;
        for(unsigned x=0;x<w;x++){
            unsigned sx=(unsigned)((uint64_t)x*320u/w);size_t at=(size_t)sy*320u+sx;
            row[x]=fb->pixels[at];
            if(m->capture.ink[at])continue;
            double px=(x+0.5)*320.0/w;
            for(unsigned j=m->capture.count;j>0;j--){
                const AvpMenuLayerR872 *l=&m->capture.layer[j-1];
                if((int)sx<l->x||(int)sx>=l->x+l->w||(int)sy<l->y||(int)sy>=l->y+l->h)continue;
                const AvpGpuRgbImage *t=im[j-1];if(!t)break;
                int tx=(int)((px-l->x)*t->width/l->source_w),ty=(int)((py-l->y)*t->height/l->source_h);
                if(tx<0)tx=0;
                if(tx>=t->width)tx=t->width-1;
                if(ty<0)ty=0;
                if(ty>=t->height)ty=t->height-1;
                const uint8_t *q=t->rgb+((size_t)ty*t->width+tx)*3u;
                unsigned phase=l->brightness>16u?16u:l->brightness;
                row[x]=((uint32_t)(q[0]*phase/16u)<<16)|((uint32_t)(q[1]*phase/16u)<<8)|(q[2]*phase/16u);break;
            }
        }
    }
    return 1;
}
#endif
