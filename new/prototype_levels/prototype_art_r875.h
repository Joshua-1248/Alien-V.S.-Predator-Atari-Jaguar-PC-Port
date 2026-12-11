#ifndef AVP_PROTOTYPE_ART_R875_H
#define AVP_PROTOTYPE_ART_R875_H
#include "jaguar/avp_gpu/bridge.h"
#include "pc/pc_hi_res_textures.h"
#include "early_levels_r880.h"
#include "jaguar/cry.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int prototype_decode_r880(const char *root,int group,unsigned id,AvpGpuRgbImage *im){
    char path[4096];
    if(group==3){
        unsigned char *raw=malloc(32768);if(!raw)return 0;
        int n=snprintf(path,sizeof(path),"%s/1993-10-13/original_textures",root);char name[100];snprintf(name,sizeof(name),"oct_1993_CRY16_environment_%02u_original.cry16",id);
        if(n<0||(size_t)n>=sizeof(path)||!avp_proto_read_r873(path,name,raw,32768)){free(raw);return 0;}
        /* The original 68000 initializer scans row-major columns. It
         * fills the first zero run with F0FF (page 5) or page 7 (page 6). */
        if(id==5||id==6){
            unsigned char *fill=NULL;
            if(id==6){fill=malloc(32768);if(!fill||!avp_proto_read_r873(path,"oct_1993_CRY16_environment_07_original.cry16",fill,32768)){free(fill);free(raw);return 0;}}
            for(unsigned x=0;x<128;x++){unsigned y=0;while(y<128&&(raw[2*(y*128+x)]||raw[2*(y*128+x)+1]))y++;
                while(y<128&&!raw[2*(y*128+x)]&&!raw[2*(y*128+x)+1]){unsigned k=2*(y*128+x);raw[k]=fill?fill[k]:0xf0;raw[k+1]=fill?fill[k+1]:0xff;y++;}}
            free(fill);
        }
        im->width=im->height=128;im->rgb=malloc(128u*128u*3u);im->cry16=malloc(32768);
        if(!im->rgb||!im->cry16){free(raw);avp_gpu_free_rgb_image(im);return 0;}
        for(unsigned y=0;y<128;y++)for(unsigned x=0;x<128;x++){unsigned src=(y*128u+x)*2u,dst=y*128u+x;u16 c=(u16)((raw[src]<<8)|raw[src+1]);im->cry16[dst]=c;avp_jaguar_cry16_to_rgb(c,&im->rgb[dst*3],&im->rgb[dst*3+1],&im->rgb[dst*3+2]);}
        free(raw);return 1;
    }
    int n=snprintf(path,sizeof(path),"%s/%s/original_textures/jp90/JP90_%02u_original_record.jp90",root,avp_early_directory_r880(group),id);
    if(n<0||(size_t)n>=sizeof(path))return 0;
    FILE *f=fopen(path,"rb");if(!f)return 0;u8 h[8];int ok=0;
    if(fread(h,1,8,f)==8&&!memcmp(h,"JP90",4)){
        size_t len=((size_t)h[4]<<24)|((size_t)h[5]<<16)|((size_t)h[6]<<8)|h[7];
        if(len>=8&&len<=1048576){u8 *p=malloc(len);if(p){if(fread(p,1,len,f)==len&&fgetc(f)==EOF&&!ferror(f))ok=avp_gpu_decode_jagpeg(p,len,90,1,im)&&im->width==128&&im->height==128;free(p);}}
    }
    fclose(f);if(!ok)avp_gpu_free_rgb_image(im);return ok;
}
static int prototype_profile_r880(const char *root,int group,unsigned id,AvpHiresApertureR869 *p){
    if(group==3){
        if(id!=5&&id!=6)return 0;
        char dir[4096],name[100];int n=snprintf(dir,sizeof(dir),"%s/1993-10-13/original_textures",root);snprintf(name,sizeof(name),"oct_1993_CRY16_environment_%02u_original.cry16",id);
        unsigned char *raw=malloc(32768);float *edges=calloc(256,sizeof(float));
        if(n<0||(size_t)n>=sizeof(dir)||!raw||!edges||!avp_proto_read_r873(dir,name,raw,32768)){free(raw);free(edges);return 0;}
        for(unsigned x=0;x<128;x++){unsigned y=0;while(y<128&&(raw[2*(y*128+x)]||raw[2*(y*128+x)+1]))y++;
            if(y==128)continue;
            unsigned lo=y;
            while(y<128&&!raw[2*(y*128+x)]&&!raw[2*(y*128+x)+1])y++;
            edges[x*2]=(float)((int)lo-64);edges[x*2+1]=(float)((int)y-64);}
        free(raw);free(p->edges);p->edges=edges;p->width=128;p->runs_r892=0;return 1;
    }
    if(group!=2)return 0;
    char dir[4096],name[40];int n=snprintf(dir,sizeof(dir),"%s/1993-08-18/original_textures/jp90",root);unsigned char raw[256];snprintf(name,sizeof(name),"profile_%02u.bin",id);
    if(n<0||(size_t)n>=sizeof(dir)||!avp_proto_read_r873(dir,name,raw,sizeof(raw)))return 0;
    float *edges=malloc(256*sizeof(float));if(!edges)return 0;
    for(unsigned i=0;i<256;i++){int v=raw[i]<128?raw[i]:(int)raw[i]-256;if(v< -64||v>64){free(edges);return 0;}edges[i]=(float)v;}
    free(p->edges);p->edges=edges;p->width=128;p->runs_r892=0;return 1;
}
#endif
