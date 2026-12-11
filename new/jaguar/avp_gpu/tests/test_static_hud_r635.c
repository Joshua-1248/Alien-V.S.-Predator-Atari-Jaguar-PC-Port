#include "../software_renderer.c"
#include <assert.h>
#include <time.h>
static void ref(AvpStaticHudPassR634 *p){
    AvpJaguarFramebuffer *fb=p->fb;const AvpGpuRgbImage *im=p->im;const unsigned char *dynamic=p->dynamic;
    const AvpFilterPlan plan=p->plan;const unsigned mode=p->mode;u32 *mask=p->mask;const unsigned mask_stride=p->mask_stride;
    for(unsigned y=0;y<fb->height;y++){
        const double native_y=((double)y+0.5)*228.0/fb->height;
        if(native_y<14.0||native_y>=214.0)continue;
        /* The point HUD compositor expands native texels using inverse
         * floor mapping. Use the identical ownership, not the PNG's
         * centre sample, at fractional viewport scales. */
        const unsigned mask_y=mode==AVP_TEXFILTER_NEAREST?
            (unsigned)((uint64_t)y*228u/fb->height):(unsigned)native_y;
        if(mask_y<14u||mask_y>=214u)continue;
        const double v=(native_y-14.0)/200.0;
        for(unsigned x=0;x<fb->width;x++){
            const double native_x=((double)x+0.5)*320.0/fb->width;
            const unsigned mask_x=mode==AVP_TEXFILTER_NEAREST?
                (unsigned)((uint64_t)x*320u/fb->width):(unsigned)native_x;
            if(dynamic[(mask_y-14u)*320u+mask_x])continue;
            const double u=native_x/320.0;
            unsigned alpha=0;
            u32 c=avp_filter_sample_prepared(im,NULL,u,v,plan,0,0,k_cry_rgb,&alpha);
            if(!alpha)continue;
            size_t at=(size_t)y*fb->width+x;
            fb->pixels[at]=alpha==255u?c:
                avp_gpu_hires_alpha_blend(fb->pixels[at],c,alpha);
            if(mask)mask[(size_t)y*mask_stride+x]=1u;
        }
    }
}
static uint32_t rng=634;static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static volatile uint32_t sink;
int main(int argc,char **argv){
 (void)argv;ensure_cry_rgb_table();r557_surface=NULL;
 const unsigned dims[][2]={{853,607},{1920,1080},{1921,1081},{2560,1440},{3840,2160}};unsigned long long checks=0,cases=0;
 unsigned char dynamic[320*200];
 const unsigned iw=1280,ih=800;size_t texn=(size_t)iw*ih;uint8_t *rgb=malloc(texn*3),*alpha=malloc(texn);assert(rgb&&alpha);
 for(size_t i=0;i<texn*3;i++)rgb[i]=rnd()>>24;
 for(unsigned k=0;k<5;k++){if(argc>1&&k!=3)continue;unsigned w=dims[k][0],h=dims[k][1],stride=w+7;size_t n=(size_t)w*h,mn=(size_t)stride*h;
  u32 *a=malloc((n+2)*4),*b=malloc((n+2)*4),*ma=malloc((mn+2)*4),*mb=malloc((mn+2)*4);assert(a&&b&&ma&&mb);
  AvpJaguarFramebuffer fa={w,h,a+1},fb={w,h,b+1};
  for(unsigned pat=0;pat<5;pat++){
   for(size_t i=0;i<texn;i++)alpha[i]=pat==0?255:pat==1?(uint8_t)(rnd()>>24):pat==2?(i%17==0?128:0):pat==4?255:0;
   for(unsigned y=0;y<200;y++)for(unsigned x=0;x<320;x++)dynamic[y*320+x]=(pat==3)?1:((y>=20&&y<45&&x>=60&&x<250)||((x+y)%47==0));
   for(unsigned mode=0;mode<3;mode+=2){for(unsigned withmask=0;withmask<2;withmask++){
    AvpGpuRgbImage im={(int)iw,(int)ih,rgb,NULL,pat==0?NULL:alpha};AvpFilterPlan plan={0,1,mode==2,0,0};
    AvpStaticHudPassR634 pa={&fa,&im,dynamic,plan,mode,withmask?ma+1:NULL,stride},pb={&fb,&im,dynamic,plan,mode,withmask?mb+1:NULL,stride};
    for(size_t i=0;i<n+2;i++)a[i]=rnd();memcpy(b,a,(n+2)*4);for(size_t i=0;i<mn+2;i++)ma[i]=rnd();memcpy(mb,ma,(mn+2)*4);
    ref(&pa);avp_r634_static_hud_composite(&pb,1);assert(!memcmp(a,b,(n+2)*4));assert(!memcmp(ma,mb,(mn+2)*4));checks+=n+2+mn+2;cases++;
    if(argc>1&&withmask&&pat!=3){double best[2]={1e9,1e9};for(unsigned rep=0;rep<3;rep++)for(unsigned i=0;i<2;i++){unsigned v=(rep+i)&1;double start=now();if(v)avp_r634_static_hud_composite(&pb,1);else avp_raster_spans(avp_r634_static_hud_rows,&pa,pa.fb->height,pa.fb->width*pa.fb->height);double dt=now()-start;if(dt<best[v])best[v]=dt;sink^=v?b[n/2]:a[n/2];}printf("%ux%u pattern=%u mode=%u %.3f %.3f %.3fx\n",w,h,pat,mode,best[0]*1000,best[1]*1000,best[0]/best[1]);fflush(stdout);}
   }}
  }
  free(a);free(b);free(ma);free(mb);
 }
 free(rgb);free(alpha);printf("PASS %llu cases %llu RGB/mask words incl guards\n",cases,checks);return 0;
}
