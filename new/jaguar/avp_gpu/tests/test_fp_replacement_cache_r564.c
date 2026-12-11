#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/fp_replacement_cache_r564.h"
#include "jaguar/avp_gpu/host_widescreen.h"
#include "jaguar/avp_gpu/fp_column_uv.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
#include <string.h>
static uint32_t rng=1234;
static uint32_t rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static uint32_t lut[65536];
static void reference(const AvpFpReplacementKey *k,uint32_t *dst,AvpFilterPlan plan){
    const double left=((double)k->width-(double)k->cw)*0.5,sx=(double)k->cw/320.0,sy=(double)k->height/228.0;
    double columns[AVP_FP_COLUMN_UV_CACHE_MAX];
    int have=avp_gpu_fp_column_uv_fill(columns,AVP_FP_COLUMN_UV_CACHE_MAX,k->x0,k->x1,left,sx,k->nx,k->sw);
    for(int y=k->y0;y<k->y1;y++)for(int x=k->x0;x<k->x1;x++){
        unsigned a=0;uint32_t color=avp_filter_sample_prepared(k->image,NULL,have?columns[x-k->x0]:(((double)x+0.5-left)/sx-k->nx)/k->sw,(((double)y+0.5)/sy-k->ny)/k->sh,plan,0,0,lut,&a);
        size_t at=(size_t)y*k->width+(unsigned)x;
        if(a)dst[at]=a==255u?color:avp_gpu_hires_alpha_blend(dst[at],color,a);
    }
}
static AvpFpReplacementKey key(const AvpGpuRgbImage *im,unsigned w,unsigned h,int nx,int ny,int sw,int sh,unsigned mode){
    unsigned cw=avp_host_wide_center_width(h);double left=((double)w-cw)*0.5,sx=(double)cw/320.0,sy=(double)h/228.0;
    int x0=(int)floor(left+nx*sx),x1=(int)ceil(left+(nx+sw)*sx),y0=(int)floor(ny*sy),y1=(int)ceil((ny+sh)*sy);
    return (AvpFpReplacementKey){im,w,h,cw,mode,sw,sh,nx,ny,x0<0?0:x0,x1>(int)w?(int)w:x1,y0<0?0:y0,y1>(int)h?(int)h:y1};
}
static AvpFilterPlan plan_for(AvpFpReplacementKey k){return avp_filter_plan(k.image,NULL,(AvpFilterDerivatives){1.0/(k.sw*((double)k.cw/320.0)),0,0,1.0/(k.sh*((double)k.height/228.0))},k.mode,0u);}
static double sec(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
    AvpGpuRgbImage im[2]={{503,317,NULL,NULL,NULL},{827,547,NULL,NULL,NULL}};
    for(unsigned j=0;j<2;j++){
        size_t n=(size_t)im[j].width*im[j].height;im[j].rgb=malloc(n*3);im[j].alpha=malloc(n);assert(im[j].rgb&&im[j].alpha);
        for(size_t i=0;i<n;i++){im[j].rgb[i*3]=(uint8_t)(rnd()>>24);im[j].rgb[i*3+1]=(uint8_t)(rnd()>>24);im[j].rgb[i*3+2]=(uint8_t)(rnd()>>24);im[j].alpha[i]=i%7==0?0:i%7==1?255:(uint8_t)(rnd()>>24);}
    }
    AvpFpReplacementCache *c=calloc(1,sizeof(*c));assert(c);uint64_t checks=0,hits=0,fallbacks=0;
    const unsigned dims[][2]={{320,228},{853,607},{1920,1080},{2560,1440}};
    for(unsigned d=0;d<4;d++){
        unsigned w=dims[d][0],h=dims[d][1];size_t n=(size_t)w*h;uint32_t *a=malloc(n*4),*b=malloc(n*4);assert(a&&b);
        for(unsigned mode=0;mode<=2;mode+=2)for(int pose=0;pose<4;pose++){
            AvpFpReplacementKey k[2]={key(&im[0],w,h,75+pose,130-pose,148,98,mode),key(&im[1],w,h,-25-pose,195,95,75,mode)};
            for(int rep=0;rep<3;rep++){
                for(size_t i=0;i<n;i++)a[i]=b[i]=rnd()&0xffffffu;
                for(unsigned j=0;j<2;j++){
                    AvpFilterPlan p=plan_for(k[j]);reference(&k[j],a,p);
                    if(!avp_fp_replacement_cached_draw(c,&k[j],b,p,lut)){reference(&k[j],b,p);fallbacks++;}else hits++;
                }
                assert(!memcmp(a,b,n*4));checks+=n;
            }
        }
        if(d==3){
            for(unsigned mode=0;mode<=2;mode+=2){AvpFpReplacementKey k=key(&im[0],w,h,75,130,148,98,mode);AvpFilterPlan p=plan_for(k);
                for(int i=0;i<3;i++)avp_fp_replacement_cached_draw(c,&k,b,p,lut);
                double t=sec();for(int i=0;i<20;i++)reference(&k,a,p);double old=sec()-t;
                t=sec();for(int i=0;i<20;i++)assert(avp_fp_replacement_cached_draw(c,&k,b,p,lut));double now=sec()-t;
                printf("1440p mode=%u reference %.3fms cache %.3fms speedup %.3fx\n",mode,old*50,now*50,old/now);
            }
        }
        free(a);free(b);
    }
    printf("pixels=%llu cached_draws=%llu fallbacks=%llu\n",(unsigned long long)checks,(unsigned long long)hits,(unsigned long long)fallbacks);
    avp_fp_replacement_cache_destroy(c);for(int i=0;i<2;i++){free(im[i].rgb);free(im[i].alpha);}return 0;
}
