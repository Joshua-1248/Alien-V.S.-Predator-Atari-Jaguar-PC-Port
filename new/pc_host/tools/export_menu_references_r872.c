/* Offline reference exporter. Uses the same retail decoder and title compositor
 * as the PC frontend. User supplies the ROM; no ROM data is built into this tool. */
#include "jaguar/avp_gpu/assets.h"
#include "jaguar/avp_gpu/frontend_renderer.h"
#include "jaguar/cry.h"
#include "jaguar/avp_gpu/frontend_fade.h"
#include "pc/pc_platform.h"
#include "mjp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int ppm(const char *dir,const char *name,const unsigned char *p,int w,int h){
    char path[4096]; if(snprintf(path,sizeof path,"%s/%s.ppm",dir,name)>=(int)sizeof path)return 0;
    FILE *f=fopen(path,"wb");if(!f)return 0;
    int ok=fprintf(f,"P6\n%d %d\n255\n",w,h)>0 && fwrite(p,3,(size_t)w*h,f)==(size_t)w*h;
    return fclose(f)==0 && ok;
}
static int emit(AvpAvpGpuState *s,const AvpRomImage *r,const char *dir,unsigned mode,unsigned id,unsigned role){
    char name[16];snprintf(name,sizeof name,"%03u",id);
    if(!avp_gpu_assets_frontend_load(s,r,mode,id,role))return 0;
    const AvpGpuRgbImage *im=&s->frontend_img[mode][role];
    if(id==234 || id==235){
        const unsigned char *src=id==234?s->avp_font:s->mjp_font;
        int w=id==234?320:224,h=id==234?96:39;
        if(!src)return 0;
        unsigned char *out=malloc((size_t)w*h*3);if(!out)return 0;
        for(int i=0;i<w*h;i++)avp_gpu_rgb16_unpack((u16)((src[2*i]<<8)|src[2*i+1]),out+3*i,out+3*i+1,out+3*i+2);
        int ok=ppm(dir,name,out,w,h);free(out);return ok;
    }
    return im->rgb && ppm(dir,name,im->rgb,im->width,im->height);
}
int main(int argc,char **argv){
    if(argc!=3){fprintf(stderr,"usage: %s ROM OUTPUT_DIR\n",argv[0]);return 2;}
    AvpRomImage r={0};char err[256];if(!avp_pc_rom_load(argv[1],&r,err,sizeof err)||!r.exact_retail_sha256){fprintf(stderr,"Expected verified retail ROM\n");return 1;}
    AvpAvpGpuState *s=calloc(1,sizeof *s);if(!s)return 1;avp_gpu_state_init(s);
    static const unsigned title[][2]={{208,0},{207,1},{237,2},{236,3},{233,4},{205,5},{232,6},{234,7}};
    int ok=1;for(unsigned i=0;i<sizeof title/sizeof *title;i++)ok&=emit(s,&r,argv[2],0,title[i][0],title[i][1]);
    AvpJaguarFramebuffer fb={0};if(!avp_jaguar_framebuffer_init(&fb,320,254))return 1;
    s->frontend_title_splash=0;s->frontend_title_menu_pending=1;s->frontend_title_menu_dim_phase=6;
    avp_gpu_frontend_present(s,&fb,AVP_MJP_TITLE,0);
    unsigned char *p=malloc(320u*240u*3u);if(!p)return 1;
    for(unsigned i=0;i<320u*240u;i++){u32 c=fb.pixels[320u*14u+i];p[3*i]=c>>16;p[3*i+1]=c>>8;p[3*i+2]=c;}
    ok&=ppm(argv[2],"title_menu",p,320,240);free(p);avp_jaguar_framebuffer_destroy(&fb);
    static const unsigned rest[][3]={{1,206,1},{1,215,2},{1,214,3},{1,213,4},{1,210,5},{1,209,6},{1,235,0},{2,230,0},{2,211,1},{2,212,2},{2,224,3},{2,219,4},{2,225,5},{2,220,6},{3,227,2},{3,228,2},{3,229,2},{4,216,0},{4,222,1},{4,217,2},{4,223,3},{4,218,4},{5,226,0},{6,221,0},{8,231,0},{9,238,0}};
    for(unsigned i=0;i<sizeof rest/sizeof *rest;i++){int result=emit(s,&r,argv[2],rest[i][0],rest[i][1],rest[i][2]);printf("FILES %u: %s\n",rest[i][1],result?"PASS":"FAIL");ok&=result;}
    avp_gpu_state_destroy(s);free(s);avp_pc_rom_free(&r);return ok?0:1;
}
