#ifndef AVP_WIDE_HUD_GEOMETRY_R850_H
#define AVP_WIDE_HUD_GEOMETRY_R850_H
#include <stdint.h>
/* Presentation only. The authored widescreen HUD is exactly 427x200,
 * placed at Jaguar display rows 14..213 of a 427x228 logical canvas.
 * Single integer mapping is shared by art, live commands, and hit masks;
 * never derive one of these coordinates by re-scaling another. */
#define AVP_WIDE_HUD_W_R850 427u
#define AVP_WIDE_HUD_H_R850 200u
#define AVP_WIDE_HUD_NATIVE_H_R850 228u
static inline unsigned avp_wide_hud_art_x_r850(unsigned x,unsigned w){
    return (unsigned)((uint64_t)x*427u/w);
}
static inline unsigned avp_wide_hud_native_y_r850(unsigned y,unsigned h){
    return (unsigned)((uint64_t)y*228u/h);
}
static inline void avp_wide_hud_seams_r850(unsigned species,unsigned y,unsigned *a,unsigned *b){
    *a=species==0u?(y>=125u?128u:88u):species==1u?102u:106u;
    *b=species==0u?234u:species==1u?228u:y>=160u?180u:222u;
}
/* Source-pixel insertion widths are artwork data, not assumptions about 16:9.
 * The Alien's right rail was authored at +109 and its middle at +53;
 * Marine/Predator are +107 and +54. These values were measured against
 * the 320x200 and 427x200 source alpha masks, not guessed from screen size.
 * The OpenGL shader consumes these same macros, never separate constants. */
#define AVP_WIDE_MID_OTHER_R857 54
#define AVP_WIDE_MID_ALIEN_R857 53
#define AVP_WIDE_RIGHT_OTHER_R857 107
#define AVP_WIDE_RIGHT_ALIEN_R857 109
static inline unsigned avp_wide_hud_mid_shift_r857(unsigned species){
    return species==1u?AVP_WIDE_MID_ALIEN_R857:AVP_WIDE_MID_OTHER_R857;
}
static inline unsigned avp_wide_hud_right_shift_r857(unsigned species){
    return species==1u?AVP_WIDE_RIGHT_ALIEN_R857:AVP_WIDE_RIGHT_OTHER_R857;
}
static inline int avp_wide_hud_score_cell_r857(unsigned species,int x,unsigned y){
    if(species==0u)return y>=22u&&y<31u&&x>=151&&x<231;
    if(species==1u)return y>=24u&&y<34u&&x>=148&&x<228;
    return y>=24u&&y<36u&&x>=111&&x<221;
}
/* Returns original 320-column ink coordinate; -1 denotes transparent
 * expansion space. Art remains 427-wide and never uses this inverse. */
static inline int avp_wide_hud_native_x_r850(unsigned species,unsigned art_x,unsigned native_y){
    unsigned a,b;avp_wide_hud_seams_r850(species,native_y,&a,&b);
    const unsigned mid=avp_wide_hud_mid_shift_r857(species);
    const unsigned right=avp_wide_hud_right_shift_r857(species);
    if(art_x<a)return (int)art_x;
    if(art_x>=a+mid&&art_x<b+mid)return (int)(art_x-mid);
    if(art_x>=b+right&&art_x<427u)return (int)(art_x-right);
    return -1;
}
static inline unsigned avp_wide_hud_art_from_native_r850(unsigned species,unsigned native_x,unsigned native_y){
    unsigned a,b;avp_wide_hud_seams_r850(species,native_y,&a,&b);
    return native_x<a?native_x:native_x<b?native_x+avp_wide_hud_mid_shift_r857(species):
           native_x+avp_wide_hud_right_shift_r857(species);
}
/* HUD popup text belongs to the unchanged, centered 4:3 message plane,
 * NOT to the species-specific seam insertion of the 427-wide artwork.
 * Return -1 outside the message plane. OpenGL's existing wide_map_q_r856
 * uses this same 4:3 projection before sampling the native message tape. */
static inline int avp_wide_hud_popup_x_r865(unsigned x,unsigned w,unsigned h){
    if(!w||!h||x>=w)return -1;
    unsigned center=(unsigned)(((uint64_t)h*4u+1u)/3u);
    if(center>w)center=w;
    const unsigned left=(w-center)/2u;
    if(x<left||x>=left+center)return -1;
    return (int)(((uint64_t)(x-left)*320u)/center);
}
/* Exact same physical score pixels with the 320-wide or 427-wide HUD.
 * Dynamic text has its own stationary 4:3 center, independent of the
 * widened static-rail image. All other native operations use panel seams. */
static inline int avp_wide_hud_screen_native_x_r857(unsigned species,unsigned x,
                                                    unsigned w,unsigned h,unsigned ny)
{
    if(!w||!h||x>=w)return -1;
    const unsigned art_x=avp_wide_hud_art_x_r850(x,w);
    const int original=avp_wide_hud_native_x_r850(species,art_x,ny);
    if(ny<22u||ny>=36u)return original; /* Score occupies only 14 rows. */
    const unsigned center=(unsigned)(((uint64_t)h*4u+1u)/3u);
    if(center<=w){
        const unsigned left=(w-center)/2u;
        if(x>=left&&x<left+center){
            const int centered=(int)(((uint64_t)(x-left)*320u)/center);
            if(avp_wide_hud_score_cell_r857(species,centered,ny))return centered;
        }
    }
    /* Suppress the old, a few pixels displaced, score placement. */
    if(avp_wide_hud_score_cell_r857(species,original,ny))return -1;
    return original;
}
#endif
