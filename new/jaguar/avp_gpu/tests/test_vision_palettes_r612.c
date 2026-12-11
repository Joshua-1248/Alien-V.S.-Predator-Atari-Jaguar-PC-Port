#define _POSIX_C_SOURCE 200809L
#include "../thermal_vision.h"
#include "../vision_palettes_r612.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <float.h>
#include <math.h>
static u32 seed=612;static u32 rnd(void){seed=seed*1664525u+1013904223u;return seed;}
#ifdef R612_BENCH
extern void base_avp_predator_infrared_prepare_r607(AvpInfraredPassR607 *);
extern void base_avp_predator_infrared_fixed_r596(u32 *,const u32 *,const float *,unsigned,unsigned,int);
extern void base_avp_predator_background_fixed_r596(u32 *,const u32 *,unsigned,unsigned,unsigned);
extern void base_avp_thermal_composite_fixed_r596(const u32 *,u32 *,unsigned,unsigned,unsigned,unsigned);
extern void base_avp_thermal_composite_blocks_r595(const u32 *,u32 *,size_t,unsigned);
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void bench(u32 *a,const u32 *src,const u32 *mask,const u32 *records,const float *depth,unsigned w,unsigned h,unsigned kind,unsigned style){
    const size_t n=(size_t)w*h;double best[2]={1e9,1e9};
    for(unsigned rep=0;rep<10;rep++)for(unsigned q=0;q<2;q++){
        unsigned opt=q^(rep&1u);memcpy(a,src,n*4);double t=now();
        if(kind==0){if(opt)avp_predator_infrared_fixed_r596(a,mask,depth,w,h,0);else base_avp_predator_infrared_fixed_r596(a,mask,depth,w,h,0);}
        else if(kind==1){if(opt)avp_predator_background_fixed_r596(a,mask,w,h,style);else base_avp_predator_background_fixed_r596(a,mask,w,h,style);}
        else if(kind==2){if(opt)avp_thermal_composite_fixed_r596(records,a,w,h,6,style);else base_avp_thermal_composite_fixed_r596(records,a,w,h,6,style);}
        else {if(opt)avp_thermal_composite_blocks_r595(records,a,n,style);else base_avp_thermal_composite_blocks_r595(records,a,n,style);}
        double dt=(now()-t)*1e6;if(rep>1&&dt<best[opt])best[opt]=dt;
    }
    printf("%ux%u kind=%u style=%u R611=%.3f us R612=%.3f us speedup=%.3fx\n",w,h,kind,style,best[0],best[1],best[0]/best[1]);
}
#endif
int main(void){
    const u32 *bg[]={avp_bg_thermal_r612,avp_bg_em_r612};
    const u32 *act[]={avp_actor_thermal_r612,avp_actor_em_r612,avp_actor_ir_r612};
    AvpInfraredPassR607 pass={0};avp_predator_infrared_prepare_r607(&pass);
    for(unsigned i=0;i<256;i++){
        assert(pass.near_palette[i]==avp_predator_infrared_background_depth_color(i*0x010101u,1));
        assert(pass.far_palette[i]==avp_predator_infrared_background_depth_color(i*0x010101u,5));
        for(unsigned style=1;style<=2;style++)assert(bg[style-1][i]==avp_predator_background_color(style,i*0x010101u,0,0));
        assert(act[0][i]==avp_thermal_heat_palette(i-1u));assert(act[1][i]==avp_thermal_palette(i-1u));assert(act[2][i]==avp_infrared_palette(i-1u));
    }
    const size_t max=3840u*1440u;u32 *src=malloc(max*4),*a=malloc(max*4),*b=malloc(max*4),*mask=malloc(max*4),*records=malloc(max*4);float *depth=malloc(max*sizeof *depth);assert(src&&a&&b&&mask&&records&&depth);
    const unsigned dims[][2]={{1,1},{319,65},{320,64},{321,67},{853,607},{1280,720},{2560,1440},{3840,1440}};
    const float edge[]={NAN,INFINITY,-INFINITY,FLT_MAX,0,-1,0.5f,1,1.00000012f,2,3,4,4.9999995f,5,8};
    unsigned long long comparisons=0;
    for(unsigned j=0;j<sizeof dims/sizeof dims[0];j++)for(unsigned pattern=0;pattern<4;pattern++){
        unsigned w=dims[j][0],h=dims[j][1];size_t n=(size_t)w*h;
        for(size_t k=0;k<n;k++){src[k]=rnd();mask[k]=pattern==0?0:pattern==1?1:pattern==2?((rnd()>>31)?1u:0u):((k/128u)&1u);records[k]=pattern==0?0:pattern==1?(rnd()|1u):pattern==2?((rnd()>>31)?rnd():0):((k%37u==0)?rnd():0);depth[k]=edge[k%(sizeof edge/sizeof edge[0])];}
        for(unsigned style=1;style<=3;style++){
#define CHECK(old,new) do {memcpy(a,src,n*4);memcpy(b,src,n*4);old;new;assert(!memcmp(a,b,n*4));comparisons+=n;}while(0)
            CHECK(avp_thermal_composite_full(records,a,n,style),avp_thermal_composite_blocks_r595(records,b,n,style));
            CHECK(avp_thermal_composite_full(records,a,n,style),avp_thermal_composite_lut_r585(records,b,n,style));
            CHECK(avp_thermal_composite_vmode(records,a,w,h,6,style),avp_thermal_composite_fixed_r596(records,b,w,h,6,style));
            if(style<=2){
                CHECK(avp_predator_background_composite_rgb16(a,mask,w,h,style),avp_predator_background_fixed_r596(b,mask,w,h,style));
                CHECK(avp_predator_background_composite_full(a,mask,NULL,w,h,style,0),avp_predator_background_blocks_r596(b,mask,w,h,style));
            }
        }
        for(int mode=0;mode<5;mode++){
            const float *d=pattern==0?NULL:depth;
            CHECK(avp_predator_infrared_background_composite_depth_rgb16(a,mask,d,w,h,mode),avp_predator_infrared_fixed_r596(b,mask,d,w,h,mode));
        }
#undef CHECK
    }
    printf("PASS 1792 exact palette entries; %llu exact pixel comparisons\n",comparisons);fflush(stdout);
#ifdef R612_BENCH
    if(!getenv("NO_BENCH")){
        double best[2]={1e9,1e9};
        for(unsigned rep=0;rep<10;rep++)for(unsigned q=0;q<2;q++){
            const unsigned opt=q^(rep&1u);double t=now();for(unsigned i=0;i<10000;i++){if(opt)avp_predator_infrared_prepare_r607(&pass);else base_avp_predator_infrared_prepare_r607(&pass);}
            double dt=(now()-t)*100.0;if(rep>1&&dt<best[opt])best[opt]=dt;
        }
        printf("prepare R611=%.3f us R612=%.3f us speedup=%.3fx\n",best[0],best[1],best[0]/best[1]);
        for(unsigned p=0;p<3;p++){
            for(size_t k=0;k<max;k++){src[k]=rnd();mask[k]=p==0?0:p==1?((k/128u)&1u):1u;records[k]=p==0?(rnd()|1u):p==1?(k%17==0?rnd():0):0u;depth[k]=p==0?2.75f:FLT_MAX;}
            printf("pattern=%u\n",p);
            for(unsigned j=0;j<3;j++){
                unsigned w=j==0?320:j==1?2560:3840,h=j==0?64:1440;
                bench(a,src,mask,records,depth,w,h,0,3);
                bench(a,src,mask,records,depth,w,h,1,2);
                bench(a,src,mask,records,depth,w,h,2,3);
                bench(a,src,mask,records,depth,w,h,3,3);
            }
        }
    }
#endif
    free(src);free(a);free(b);free(mask);free(records);free(depth);return 0;
}
