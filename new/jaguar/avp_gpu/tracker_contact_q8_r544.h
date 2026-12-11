#ifndef AVP_TRACKER_CONTACT_Q8_R544_H
#define AVP_TRACKER_CONTACT_Q8_R544_H
#include <stdint.h>
#include <math.h>
/* Retail MAZE4 contact arithmetic, from GPU PCs F034C2..F03534.
 * Input: packed signed camera-space Q8 coordinates, not world coordinates.
 * Output: HUD-local top-left of 8x7 BLIPS cell, Q16 metre distance.
 * A contact at exactly 15m is rejected. No signed overflow: the largest
 * input magnitude is 32768, and the raster arithmetic runs only in range. */
typedef struct AvpTrackerContactQ8 {
    uint32_t distance;
    int x,y;
    unsigned phase;
} AvpTrackerContactQ8;
#define AVP_TRACKER_MAX_Q16 (15u*65536u)
static inline int avp_tracker_project_q8(int16_t x,int16_t z,AvpTrackerContactQ8 *out)
{
    const int ax=x<0?-(int)x:(int)x,az=z<0?-(int)z:(int)z;
    const unsigned low=(unsigned)(ax<az?ax:az);
    const uint32_t d=768u*((unsigned)ax+(unsigned)az)-512u*low;
    if(d>=AVP_TRACKER_MAX_Q16)return 0;
    out->distance=d;
    /* GPU adds 0.5 to the 60/151 origin BEFORE extracting the upper word. */
    out->x=(0x3c8000+(int)x*1791)/65536;
    out->y=(0x978000-(int)z*1791)/65536;
    out->phase=(unsigned)(ax|az)&7u;
    return 1;
}
/* Retail MAZE1, GPU F036E0..F03700 and F03782..F0378C.
 * Guest subtraction and MAC wrap modulo 2^32; IMULTN consumes signed
 * low words. Explicit sign conversion/ASR avoids C signed overflow. */
static inline int32_t avp_tracker_signed32(uint32_t u)
{
    return u<=INT32_MAX?(int32_t)u:(int32_t)((int64_t)u-INT64_C(4294967296));
}
static inline int16_t avp_tracker_signed16(uint32_t u)
{
    u&=65535u;
    return u<=INT16_MAX?(int16_t)u:(int16_t)((int32_t)u-65536);
}
static inline int32_t avp_tracker_asr(int32_t x,unsigned n)
{
    const int64_t den=INT64_C(1)<<n;
    return (int32_t)(x>=0?x/den:-((-(int64_t)x+den-1)/den));
}
static inline uint32_t avp_tracker_camera_q8(uint32_t wx,uint32_t wy,
    uint32_t px,uint32_t py,int32_t cs,int32_t sn)
{
    const int16_t dx=avp_tracker_signed16((uint32_t)avp_tracker_asr(avp_tracker_signed32(wx-px),8));
    const int16_t dy=avp_tracker_signed16((uint32_t)avp_tracker_asr(avp_tracker_signed32(wy-py),8));
    const int16_t c=avp_tracker_signed16((uint32_t)cs),s=avp_tracker_signed16((uint32_t)sn);
    const int32_t x=avp_tracker_asr(avp_tracker_signed32((uint32_t)((int64_t)dy*c+(int64_t)dx*s)),15);
    const int32_t z=avp_tracker_asr(avp_tracker_signed32((uint32_t)((int64_t)dx*c-(int64_t)dy*s)),15);
    return ((uint32_t)x<<16)|((uint32_t)z&65535u);
}
static inline int avp_tracker_project_world(uint32_t wx,uint32_t wy,
    uint32_t px,uint32_t py,int32_t cs,int32_t sn,AvpTrackerContactQ8 *out)
{
    const uint32_t packed=avp_tracker_camera_q8(wx,wy,px,py,cs,sn);
    return avp_tracker_project_q8(avp_tracker_signed16(packed>>16),avp_tracker_signed16(packed),out);
}
/* Host camera adapter. Preserve R542's existing rounded-Q8 phase input.
 * This does NOT claim to reconstruct MAZE1's world-to-camera transform. */
static inline int avp_tracker_project_host(double lat,double fwd,AvpTrackerContactQ8 *out)
{
    /* A visible contact cannot have either component beyond 5 tiles.
     * Guard even invalid host inputs before converting to signed words. */
    if(!(lat>=-6.0&&lat<=6.0&&fwd>=-6.0&&fwd<=6.0))return 0;
    return avp_tracker_project_q8((int16_t)lrint(lat*256.0),(int16_t)lrint(fwd*256.0),out);
}
#endif
