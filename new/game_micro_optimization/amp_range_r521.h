#ifndef AVP_AMP_RANGE_R521_H
#define AVP_AMP_RANGE_R521_H
#include <stdint.h>
/* A signed comparison chooses the direction before unsigned subtraction.
 * The exact distance between two int32_t values fits in uint32_t, including
 * INT32_MIN to INT32_MAX. No signed overflow or wraparound false positives. */
static inline uint32_t avp_amp_distance_r521(int32_t a,int32_t b)
{
    uint32_t d=(uint32_t)a-(uint32_t)b;
    return a<b ? 0u-d : d;
}
static inline int avp_amp_axis_range_r521(int32_t a,int32_t b,uint32_t lim)
{
    return avp_amp_distance_r521(a,b)<=lim;
}
#endif
