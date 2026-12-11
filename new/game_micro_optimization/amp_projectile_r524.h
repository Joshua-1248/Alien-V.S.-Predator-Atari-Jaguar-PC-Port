#ifndef AVP_AMP_PROJECTILE_R524_H
#define AVP_AMP_PROJECTILE_R524_H
#include <stdint.h>
/* Only valid after collmap_amp has established equal integer cell words.
 * In that case the signed coordinate difference equals the fraction difference,
 * including negative coordinates. Bias the bounded difference, then compare
 * unsigned so both sides of the original inclusive square are checked. */
static inline int avp_amp_projectile_axis_r524(int32_t a,int32_t b,uint32_t lim)
{
    return (uint32_t)((int32_t)(uint16_t)a-(int32_t)(uint16_t)b)+lim<=2u*lim;
}
#endif
