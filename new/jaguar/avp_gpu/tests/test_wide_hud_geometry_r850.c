#include "../wide_hud_geometry_r850.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    const unsigned dims[][2]={{427,228},{1608,900},{1920,1080},{2560,1440},{3440,1440},{3840,2160}};
    unsigned long long checked=0;
    for(unsigned sp=0;sp<3;sp++)for(unsigned y=0;y<228;y++)for(unsigned x=0;x<320;x++){
        unsigned mapped=avp_wide_hud_art_from_native_r850(sp,x,y);
        /* The Alien's +109 right-side layout intentionally crops the last
         * two native columns, exactly as the user-authored artwork does. */
        if(mapped>=427u){assert(sp==1u&&x>=318u);checked++;continue;}
        assert(avp_wide_hud_native_x_r850(sp,mapped,y)==(int)x);checked++;
    }
    for(unsigned d=0;d<sizeof(dims)/sizeof(dims[0]);d++){
        unsigned w=dims[d][0],h=dims[d][1];
        for(unsigned sp=0;sp<3;sp++)for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            unsigned ay=avp_wide_hud_native_y_r850(y,h);
            unsigned ax=avp_wide_hud_art_x_r850(x,w);
            int sx=avp_wide_hud_native_x_r850(sp,ax,ay);
            assert(ax<427&&ay<228);
            assert(sx<320);
            if(sx>=0)assert(avp_wide_hud_art_from_native_r850(sp,(unsigned)sx,ay)==ax);
            checked++;
        }
    }
    /* These offsets are measured from the users' actual standard/wide HUD
     * alpha masks. In particular, Alien's energy strip is 246..289 in the
     * standard PNG but 355..398 in the 427-wide PNG (+109, NOT +107). */
    assert(avp_wide_hud_art_from_native_r850(0u,250u,25u)==357u);
    assert(avp_wide_hud_art_from_native_r850(1u,246u,25u)==355u);
    assert(avp_wide_hud_art_from_native_r850(2u,250u,25u)==357u);
    assert(avp_wide_hud_art_from_native_r850(1u,148u,27u)==201u);
    /* Score ink must not jump by 2-3 screen pixels when Widescreen HUD is
     * toggled. For every tested resolution, the screen-coordinate inverse
     * must reproduce the exact centered-standard score source pixel. */
    for(unsigned d=0;d<sizeof(dims)/sizeof(dims[0]);d++){
        unsigned w=dims[d][0],h=dims[d][1];
        unsigned cw=(unsigned)(((uint64_t)h*4u+1u)/3u);
        if(cw>w)continue;
        unsigned left=(w-cw)/2u;
        for(unsigned sp=0;sp<3u;sp++){
            const unsigned row=sp==0u?27u:sp==1u?29u:30u;
            const unsigned y=(unsigned)(((uint64_t)row*h+227u)/228u);
            for(unsigned x=0;x<w;x++){
                int native=avp_wide_hud_screen_native_x_r857(sp,x,w,h,row);
                if(x>=left&&x<left+cw){
                    const int standard=(int)(((uint64_t)(x-left)*320u)/cw);
                    if(avp_wide_hud_score_cell_r857(sp,standard,row))assert(native==standard);
                }
                if(avp_wide_hud_score_cell_r857(sp,native,row)){
                    assert(x>=left&&x<left+cw);
                    assert(native==(int)(((uint64_t)(x-left)*320u)/cw));
                }
                checked++;
            }
            (void)y;
        }
    }
    printf("PASS R857: %llu shared HUD geometry checks, Alien +109 right rail, exact physical score stability\n",checked);
}
