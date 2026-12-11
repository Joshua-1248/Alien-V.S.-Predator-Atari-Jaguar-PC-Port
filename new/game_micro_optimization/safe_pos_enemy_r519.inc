/* R518: width-46 actor movement on interior cells of ordinary 64x64 maps.
 * Exact same wall and reflected-door logic as R517. No cell or door caching.
 * The caller establishes the 64x64 binding and interior coordinates, so all
 * four neighbors exist. Noneligible maps/widths/edges keep the R517 path. */
static inline u8 safe_pos_enemy46(const u8 *map,unsigned x,unsigned y,u16 fx,u16 fy,u8 height)
{
    enum { near=46u<<9, far=65535u-near, span=far-near };
    const int midx=(unsigned)fx-near<=span, midy=(unsigned)fy-near<=span;
    if(midx&&midy)return AVP_COLL_SAFE;
    const u8 *c=map+(y<<9)+(x<<3);
    if(midy){const unsigned hs=(fx>>14)&2u;return corner_wall(c,hs,hs==0u?(u16)~fy:fy,height,x,y,64,64);}
    if(midx){const unsigned vs=1u|((fy>>14)&2u);return corner_wall(c,vs,vs==1u?fx:(u16)~fx,height,x,y,64,64);}
    /* Outside the midpoint band, the high fractional bit identifies the side. */
    const unsigned hs=(fx>>14)&2u,vs=1u|((fy>>14)&2u);
    const int left=hs==0u,top=vs==1u;
    const unsigned a=c[(int)hs+((int)vs-2)*512];
    const unsigned b=c[(int)vs+((int)hs-1)*8];
    if(!(a|b|c[hs]|c[vs])&&!fullbits[0])return AVP_COLL_SAFE;
    if(corner_outside_solid(a,left==top)||corner_outside_solid(b,left!=top))return AVP_COLL_WALL;
    const u8 lr=corner_wall(c,hs,left?(u16)~fy:fy,height,x,y,64,64);
    if(lr==AVP_COLL_WALL)return lr;
    const u8 tb=corner_wall(c,vs,top?fx:(u16)~fx,height,x,y,64,64);
    return tb==AVP_COLL_WALL?tb:(u8)(lr|tb);
}
