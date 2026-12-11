#ifndef AVP_FRAME_COPY_POLICY_R621_H
#define AVP_FRAME_COPY_POLICY_R621_H
#include "../pc_host/include/pc/pc_scanlines.h"
/* Preserve streaming stores when the server is the next consumer. Limit
 * cached stores to the tested 1080p/1440p region with substantial CPU
 * post-processing. Sparse scanlines and larger surfaces keep R620. */
static inline int avp_frame_copy_cached_eligible_r621(unsigned w,unsigned h,
    int hardware,int stereo,int vignette,const AvpPcScanlines *s)
{
    if(hardware||stereo||w<1920u||h<1080u||w>2561u||h>1441u)return 0;
    if(avp_scanline_active(s))return s->thickness*2u>=s->spacing && s->strength>=35u;
    return vignette;
}
#endif
