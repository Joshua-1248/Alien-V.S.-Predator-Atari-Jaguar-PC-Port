#ifndef AVP_AMP_NEIGHBOR_R522_H
#define AVP_AMP_NEIGHBOR_R522_H
#include <stdint.h>
/* The caller has already checked the horizontal neighbor on the live grid.
 * No callback, write, or actor movement occurs between the two checks.
 * The remaining Y and diagonal tests preserve the original order and strict
 * fractional thresholds, including all out-of-grid positions.
 * R523: use the actual live-owner query, NOT raw nonzero grid words.
 * The caller supplies amp_grid_nonzero (inlined when possible). */
static inline int avp_amp_after_x_clear_r522(int (*occupied)(int,int),int32_t px,int32_t py,int dx,int dy,int queen)
{
    if(queen || !dy)return 0;
    unsigned fy=(uint16_t)py;
    if(dy<0 ? fy>=16384u : fy<=49151u)return 0;
    int x=(int)((uint32_t)px>>16),y=(int)((uint32_t)py>>16);
    if(occupied(x,y+dy))return 1;
    unsigned fx=(uint16_t)px;
    if(dx && (dx<0 ? fx<16384u : fx>49151u))
        return occupied(x+dx,y+dy);
    return 0;
}
#endif
