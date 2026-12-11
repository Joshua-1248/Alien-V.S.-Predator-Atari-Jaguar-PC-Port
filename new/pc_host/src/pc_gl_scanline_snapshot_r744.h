#ifndef AVP_GL_SCANLINE_SNAPSHOT_R744_H
#define AVP_GL_SCANLINE_SNAPSHOT_R744_H
#include "../../game_micro_optimization/scanline_fast.h"
/* OpenGL keeps a CPU reference for menu/snapshot consumers after successful
 * submission. Use the existing exact cycle kernel rather than the scalar
 * filter. This does not change the optional Software micro-optimization flag. */
static inline void avp_gl_scanline_snapshot_apply_r744(const AvpPcScanlines *s,
    uint32_t *pixels,unsigned pitch,unsigned width,unsigned height)
{
#if defined(__SSE2__) && (defined(__x86_64__) || defined(_M_X64)) && !defined(AVP_GL_SNAPSHOT_FORCE_SCALAR)
    if(!avp_scanline_active(s))return;
    if(width>=4u && (uint64_t)width*height>=4096u){
        avp_micro_scanline_apply_cycle_impl(s,pixels,pitch,width,height,
            s->style>=AVP_SCAN_VERTICAL && s->thickness<=s->spacing/2u);
        return;
    }
#endif
    avp_scanline_apply(s,pixels,pitch,width,height);
}
#endif
