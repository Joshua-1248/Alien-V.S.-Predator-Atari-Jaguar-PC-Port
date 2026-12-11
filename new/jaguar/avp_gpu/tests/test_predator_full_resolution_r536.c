/* R536: exercise the actual software VMODE dispatcher, then verify both
 * full-resolution false-color compositors against scalar per-pixel oracles. */
#include "../software_renderer.c"
#include <assert.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

s16 player_type=PT_PREDATOR;
u8 invis_stat=2;
u16 pred_vision_vmode;
static uint32_t rng=12345u;
static uint32_t next(void){rng=rng*1664525u+1013904223u;return rng;}
static u16 word(u32 c,const u8 *q){return avp_jaguar_rgb_to_cry_qconv((u8)(c>>16),(u8)(c>>8),(u8)c,q,131072u);}
static u32 packed(u16 a,u16 b,unsigned mode){
    return mode==6u?(((u32)a&0xf800u)<<8)|(((u32)a&63u)<<10)|(((u32)a&0x7c0u)>>3):
        (((u32)a&255u)<<16)|((u32)a&0xff00u)|((u32)b&255u);
}
int main(int argc,char **argv){
    static const unsigned sizes[][2]={{160,114},{320,228},{427,228},{853,607},{1920,1080},{2560,1440}};
    static const u16 modes[]={0x06c7u,0x0ec3u,0x0ec3u,0x06c7u,0x06c7u};
    u8 *q=malloc(131072u);assert(q);for(size_t i=0;i<131072u;i++)q[i]=(u8)(next()>>24);
    if(argc>1){FILE *f=fopen(argv[1],"rb");assert(f&&fread(q,1,131072u,f)==131072u);fclose(f);}
    printf("QCONV=%s\n",argc>1?"retail":"synthetic");
    uint64_t vchecks=0,bchecks=0,hchecks=0,protected_checks=0;
    AvpAvpGpuState state={0};state.qconv=q;state.qconv_size=131072u;
    for(unsigned sz=0;sz<sizeof sizes/sizeof sizes[0];sz++){
        unsigned w=sizes[sz][0],h=sizes[sz][1];size_t n=(size_t)w*h;
        u32 *src=malloc(n*4u),*actual=malloc(n*4u),*mask=malloc(n*4u),*heat=malloc(n*4u);float *depth=malloc(n*sizeof(float));
        assert(src&&actual&&mask&&heat&&depth);
        for(size_t k=0;k<n;k++){src[k]=next()&0xffffffu;mask[k]=(k%3u==1u);heat[k]=(k%4u==1u)?avp_thermal_record(1u+next()%254u,src[k]):0u;depth[k]=k%5u==1u?FLT_MAX:0.25f+(float)(next()%900u)/100.0f;}
        AvpJaguarFramebuffer fb={0};fb.width=w;fb.height=h;fb.pixels=actual;
        for(unsigned enabled=0;enabled<2;enabled++)for(unsigned m=0;m<5;m++){
            pred_vision_vmode=modes[m];unsigned mode=modes[m]&6u;state.host_hud_full_resolution=(unsigned char)enabled;
            memcpy(actual,src,n*4u);present_predator_vmode(&state,&fb);
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                size_t row=(size_t)y*w;unsigned a=x,b=x;
                if(!enabled||w<=320u){unsigned words=mode==6u?320u:160u;unsigned i=(unsigned)(((uint64_t)x*words)/w);
                    a=(unsigned)(((uint64_t)((mode==6u?2u:4u)*i+1u)*w)/640u);
                    b=mode==6u?a:(unsigned)(((uint64_t)(4u*i+3u)*w)/640u);}
                assert(actual[row+x]==packed(word(src[row+a],q),word(src[row+b],q),mode));vchecks++;
            }
        }
        /* Disabled/non-Predator/uncloaked/unsupported VMODE stays unchanged. */
        state.host_hud_full_resolution=1;memcpy(actual,src,n*4u);invis_stat=0;present_predator_vmode(&state,&fb);assert(!memcmp(actual,src,n*4u));invis_stat=2;
        player_type=PT_HUMAN;present_predator_vmode(&state,&fb);assert(!memcmp(actual,src,n*4u));player_type=PT_PREDATOR;
        pred_vision_vmode=0x06c1u;present_predator_vmode(&state,&fb);assert(!memcmp(actual,src,n*4u));
#ifndef AVP_R535_NEGATIVE
        for(unsigned style=1;style<=3;style++){
            memcpy(actual,src,n*4u);avp_predator_background_composite_full(actual,mask,depth,w,h,style,2);
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                size_t k=(size_t)y*w+x;u32 expected=src[k];
                if(!mask[k]){
                    if(style==AVP_VISION_ENHANCED_INFRARED){double d;
                        if(!avp_host_flat_row_depth(((double)y+0.5)*228.0/h,2,&d))d=avp_host_ray_limit(2);
                        d+=4.0;if(depth[k]>0&&depth[k]<FLT_MAX*0.5f)d=depth[k];
                        expected=avp_predator_infrared_background_depth_color(src[k],d);
                    }else expected=avp_predator_background_color(style,src[k],(unsigned)((uint64_t)x*320u/w),(unsigned)((uint64_t)y*228u/h));
                }else protected_checks++;
                assert(actual[k]==expected);bchecks++;
            }
            memcpy(actual,src,n*4u);avp_thermal_composite_full(heat,actual,n,style);
            for(size_t k=0;k<n;k++){
                unsigned i=(heat[k]>>24)-1u;
                u32 expected=!heat[k]?src[k]:style==1?avp_thermal_heat_palette(i):style==2?avp_thermal_palette(i):avp_infrared_palette(i);
                assert(actual[k]==expected);hchecks++;
            }
        }
 #endif
        free(src);free(actual);free(mask);free(heat);free(depth);
    }
    printf("PASS VMODE=%llu background=%llu heat=%llu protected=%llu\n",(unsigned long long)vchecks,(unsigned long long)bchecks,(unsigned long long)hchecks,(unsigned long long)protected_checks);
    free(q);return 0;
}
