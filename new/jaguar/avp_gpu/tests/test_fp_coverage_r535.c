/* Real retail overlays, synthetic world with intentional RGB collisions. */
#include "../software_renderer.c"
#include <stdio.h>
#include <assert.h>
s16 player_type=PT_HUMAN,cur_wepno=0;
static AvpFirstPersonOverlayState pose;
void avp_mazescrn_get_overlay_state(AvpFirstPersonOverlayState *out){*out=pose;}
static AvpAvpGpuState state;
static u8 art[52][320*240+1];
static u32 native[320*228],empty[320*228];
static unsigned long long comparisons,collisions;
static size_t readfile(const char *dir,int file,const char *tag,u8 *out,size_t cap){
    char path[1024];snprintf(path,sizeof path,"%s/%03d_%s.bin",dir,file,tag);
    FILE *f=fopen(path,"rb");assert(f);size_t n=fread(out,1,cap,f);assert(feof(f));fclose(f);return n;
}
static void load(const char *dir,int file,int pf,unsigned colors){
    int k=file-133;u8 p[417];state.fp_img[k]=art[k];state.fp_size[k]=readfile(dir,file,"GZIP",art[k],sizeof art[k]);
    assert(readfile(dir,pf,"NONE",p,sizeof p)==colors*2);
    for(unsigned j=0;j<colors;j++)avp_jaguar_cry16_to_rgb((p[2*j]<<8)|p[2*j+1],&state.fp_pal[k][j][0],&state.fp_pal[k][j][1],&state.fp_pal[k][j][2]);
    state.fp_pal_valid[k]=colors;
}
static void reference(int file,int sw,int sh,int ox,int oy,int four){
    int k=file-133,x0=160+ox+(pose.x>>16)+(pose.swing_enabled?pose.swing_x:0),y0=114+oy+(pose.y>>16)+(pose.swing_enabled?pose.swing_y:0);
    for(int y=0;y<sh;y++)for(int x=0;x<sw;x++){
        int dx=x0+x,dy=y0+y;if(dx<0||dx>=320||dy<0||dy>=228)continue;
        unsigned pi=four?((art[k][y*((sw+1)/2)+x/2]>>((x&1)?0:4))&15):art[k][y*sw+x];
        if(pi&&pi<(four?16u:208u)){const u8 *p=state.fp_pal[k][pi];native[dy*320+dx]=(p[0]<<16)|(p[1]<<8)|p[2];}
    }
}
static void use(int id){AvpFpUseOverlayDesc d;assert(avp_gpu_fp_use_overlay_desc(id,&d));reference(d.file,d.width,d.height,d.x_offset,d.y_offset,1);}
static void verify(unsigned w,unsigned h,unsigned phase,int linear){
    size_t n=(size_t)w*h;u32 *expected=malloc(n*4),*got=malloc(n*4);assert(expected&&got);
    memset(native,255,sizeof native);
    if(pose.use1_visible&&pose.use2_visible)use(phase?pose.use2_id:pose.use1_id);
    else{if(pose.use1_visible)use(pose.use1_id);if(pose.use2_visible)use(pose.use2_id);}
    if(pose.overlay_visible){AvpFpOverlayDesc d;assert(avp_gpu_fp_overlay_desc(pose.overlay_id,&d));reference(d.file,d.width,d.height,d.x_offset,d.y_offset,0);}
    for(size_t k=0;k<n;k++)expected[k]=((u32)k*0x9e3779b9u)&0xffffff;
    if(w>=320&&h>=228)for(unsigned y=0;y<228;y++)for(unsigned x=0;x<320;x++){
        u32 c=native[y*320+x];if(c==UINT32_MAX)continue;
        unsigned xx=(unsigned)((uint64_t)(2*x+1)*w/640),yy=(unsigned)((uint64_t)(2*y+1)*h/456);
        expected[(size_t)yy*w+xx]=c;collisions++;
    }
    memcpy(got,expected,n*4);AvpJaguarFramebuffer fb={w,h,got};
    state.host_filter_mode=linear?AVP_TEXFILTER_BILINEAR:AVP_TEXFILTER_NEAREST;state.host_filter_mask=1u<<AVP_FILTER_WEAPONS;
    overlay_first_person_scaled(&state,&fb,phase,0);
    /* Independent native raster, shared established filter kernel. Point
       projection has an independent direct inverse-map reference. */
    if(linear&&!(w==320&&h==228))avp_filter_native_overlay(expected,w,h,empty,native);
    else for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
        u32 c=native[(size_t)((uint64_t)y*228/h)*320+(uint64_t)x*320/w];if(c!=UINT32_MAX)expected[(size_t)y*w+x]=c;
    }
    if(memcmp(expected,got,n*4)){fprintf(stderr,"FAIL %ux%u id=%d phase=%u linear=%d\n",w,h,pose.overlay_id,phase,linear);exit(1);}comparisons+=n;
    free(expected);free(got);
}
int main(int argc,char **argv){assert(argc==2);memset(empty,255,sizeof empty);
    for(int id=0;id<25;id++){AvpFpOverlayDesc d;assert(avp_gpu_fp_overlay_desc(id,&d));load(argv[1],d.file,d.palette_file,208);}
    for(int id=0;id<5;id++){AvpFpUseOverlayDesc d;assert(avp_gpu_fp_use_overlay_desc(id,&d));load(argv[1],d.file,d.palette_file,16);}
    const unsigned sizes[][2]={{320,228},{640,456},{853,607},{1440,1080},{160,114}};
    for(unsigned z=0;z<sizeof sizes/sizeof sizes[0];z++)for(int linear=0;linear<2;linear++){
        for(int id=0;id<25;id++){pose=(AvpFirstPersonOverlayState){0};pose.overlay_visible=1;pose.overlay_id=id;pose.swing_enabled=1;pose.swing_x=id%7-3;pose.swing_y=id%5-2;verify(sizes[z][0],sizes[z][1],0,linear);}
        for(int id=0;id<5;id++){pose=(AvpFirstPersonOverlayState){0};pose.use1_visible=1;pose.use1_id=id;verify(sizes[z][0],sizes[z][1],0,linear);}
        pose.overlay_visible=1;pose.overlay_id=6;pose.use2_visible=1;pose.use1_id=3;pose.use2_id=4;for(unsigned phase=0;phase<2;phase++)verify(sizes[z][0],sizes[z][1],phase,linear);
    }
    free(state.hud_native_tiles);printf("PASS 25 retail bodies, five flashes, combined phases, %llu host pixels, %llu deliberate RGB collisions\n",comparisons,collisions);return 0;
}
