/* R779: compare the actual software compositor with the Vulkan output-pixel
 * reference for all scanline modes, both swapchain formats and odd sizes. */
#include "pc/pc_hybrid_gpu_parity.h"
#include "pc/pc_hybrid_frame_gate.h"
#include "pc/pc_vulkan_readback_policy.h"
#include "pc/pc_crosshair.h"
#include "pc/pc_vignette.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const unsigned sizes[][2]={{1,1},{7,5},{17,31},{319,227},{640,480},{1921,1081},{2560,1440}};
    AvpPcVignetteMask mask={0};
    uint32_t world[12],foreground[12]={0};
    for(unsigned i=0;i<12;i++){world[i]=(0x123456u+i*0x13579u)&0xffffffu;
        if(i%3u==0)foreground[i]=0xff000000u|((0xfedcbau-i*0x31459u)&0xffffffu);}
    AvpHybridOverlay o={0};o.world=world;o.foreground=foreground;o.width=4;o.height=3;o.valid=1;
    unsigned cases=0;uint64_t pixels=0;
    for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);i++){
        unsigned w=sizes[i][0],h=sizes[i][1],sw=w+4,sh=h+6;
        size_t n=(size_t)w*h,bytes=(size_t)sw*sh*4u;
        uint32_t *ref=malloc(n*4u);uint8_t *rb=malloc(bytes);assert(ref&&rb);
        AvpHybridViewport v={0};assert(avp_hybrid_viewport_make(sw,sh,w,h,4,3,&v));
        assert(avp_pc_vignette_prepare(&mask,w,h));
        for(unsigned st=0;st<=100;st+=25)for(unsigned mode=0;mode<=AVP_SCAN_STYLE_COUNT;mode++){
            /* Large resolutions sample the full strength range and a subset
             * of modes; smaller odd viewports cover all combinations. */
            if(n>1000000u&&mode!=0u&&mode!=10u&&mode!=AVP_SCAN_STYLE_COUNT)continue;
            const int sway=mode%2u,swing=(int)mode*4-24;
            AvpHybridPostFx fx={st,avp_pc_crosshair_x(w,sway,swing),(int)(h/2u),
                (unsigned)avp_pc_hybrid_reticle_unit(w,h)};
            if(mode==AVP_SCAN_STYLE_COUNT)fx.crosshair_unit=0;
            AvpPcScanlines scan=avp_scanline_defaults();scan.enabled=mode<AVP_SCAN_STYLE_COUNT;
            scan.style=mode;scan.thickness=3;scan.spacing=2;scan.phase=1;scan.strength=73;
            assert(avp_hybrid_postfx_valid(&fx,w,h));
            for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
                unsigned j=(y*3/h)*4+x*4/w;
                ref[(size_t)y*w+x]=foreground[j]?foreground[j]&0xffffffu:world[j];
                assert(avp_hybrid_vignette_brightness(x,y,w,h,st)==256u-(mask.weights[(size_t)y*w+x]*st+50u)/100u);
            }
            if(fx.crosshair_unit)avp_pc_crosshair_draw(ref,w,w,h,0,0,w,h,sway,swing);
            avp_pc_vignette_apply(&mask,ref,w,w,h,0,0,w,h,st);
            avp_scanline_apply(&scan,ref,w,w,h);
            for(unsigned fmt=0;fmt<2;fmt++){
                for(unsigned y=0;y<sh;y++)for(unsigned x=0;x<sw;x++){
                    uint32_t p=(x>=v.x&&x-v.x<w&&y>=v.y&&y-v.y<h)?ref[(size_t)(y-v.y)*w+x-v.x]:0;
                    size_t at=((size_t)y*sw+x)*4u;rb[at]=(uint8_t)(fmt?p:p>>16);rb[at+1]=(uint8_t)(p>>8);
                    rb[at+2]=(uint8_t)(fmt?p>>16:p);rb[at+3]=255;
                }
                uint32_t m=99,format=fmt?AVP_VK_READBACK_BGRA8_UNORM:AVP_VK_READBACK_RGBA8_UNORM;
                assert(avp_hybrid_gpu_parity_compare_postfx_r779(rb,bytes,sw,sh,format,&v,&o,&scan,&fx,&m)&&m==0);
                rb[((size_t)v.y*sw+v.x)*4u+1]^=1;
                assert(!avp_hybrid_gpu_parity_compare_postfx_r779(rb,bytes,sw,sh,format,&v,&o,&scan,&fx,&m)&&m==1);
                cases++;pixels+=(uint64_t)sw*sh;
            }
        }
        free(ref);free(rb);
    }
    avp_pc_vignette_destroy(&mask);
    AvpHybridFrameConditions c={0};c.requested=c.wsi_ready=c.vignette=1;
    c.viewport_width=c.window_width=1920;c.viewport_height=c.window_height=1080;
    assert(avp_hybrid_frame_gate(&c)==AVP_HYBRID_FRAME_VIGNETTE);
    c.gpu_vignette=1;assert(avp_hybrid_frame_gate(&c)==AVP_HYBRID_FRAME_READY);
    c.vr_preview=1;assert(avp_hybrid_frame_gate(&c)==AVP_HYBRID_FRAME_VR_PREVIEW);
    AvpHybridPostFx bad={101,0,0,1};assert(!avp_hybrid_postfx_valid(&bad,1,1));
    bad.vignette_strength=100;bad.crosshair_unit=4;assert(!avp_hybrid_postfx_valid(&bad,1,1));
    bad.crosshair_unit=1;bad.crosshair_x=-1;assert(!avp_hybrid_postfx_valid(&bad,1,1));
    printf("R779 PASS: %u output comparisons, %llu pixels, both formats, all 12 scanline styles, corruption and fallback guards\n",cases,(unsigned long long)pixels);
    return 0;
}
