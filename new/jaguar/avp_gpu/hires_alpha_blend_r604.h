#ifndef AVP_HIRES_ALPHA_BLEND_R604_H
#define AVP_HIRES_ALPHA_BLEND_R604_H
#include <stdint.h>
/* Straight RGB blend with the original rounding. R and B occupy independent
 * 16-bit lanes: the rounded numerator is at most 65152, and the corrected
 * numerator at most 65407. Neither multiplication nor addition carries
 * into the adjacent lane. No ISA-specific instructions or persistent state. */
static inline uint32_t avp_hires_alpha_blend_r604(uint32_t bg,uint32_t fg,unsigned a)
{
    if(a>=255u)return fg;
    if(!a)return bg;
    const unsigned b=255u-a;
    uint32_t rb=(fg&0x00ff00ffu)*a+(bg&0x00ff00ffu)*b+0x007f007fu;
    rb+=0x00010001u+((rb>>8)&0x00ff00ffu);
    const unsigned g=((fg>>8)&255u)*a+((bg>>8)&255u)*b+127u;
    return ((rb>>8)&0x00ff00ffu)|((g/255u)<<8);
}
#endif
