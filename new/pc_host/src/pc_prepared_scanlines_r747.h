#ifndef AVP_PC_PREPARED_SCANLINES_R747_H
#define AVP_PC_PREPARED_SCANLINES_R747_H
#include "pc_gl_scanline_snapshot_r744.h"
/* CPU-composed frames (including OpenGL frontend and full-frame fallback)
 * need the same exact scanline filter as the retained source-world image.
 * Preserve the established optional micro path and Software/Vulkan defaults.
 * The caller still owns the existing parallel-path and map-editor guards. */
static inline void avp_pc_prepared_scanlines_r747(const AvpPcScanlines *s,
    uint32_t *pixels,unsigned pitch,unsigned width,unsigned height,
    int renderer_requested,int micro)
{
    if(micro)avp_micro_scanline_apply(s,pixels,pitch,width,height);
    else if(renderer_requested==2)
        avp_gl_scanline_snapshot_apply_r744(s,pixels,pitch,width,height);
    else avp_scanline_apply(s,pixels,pitch,width,height);
}
#endif
