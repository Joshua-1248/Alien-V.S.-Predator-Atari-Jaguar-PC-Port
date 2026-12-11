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
    if(midy){const int left=fx<near;return corner_wall(c,left?0u:2u,left?(u16)~fy:fy,height,x,y,64,64);}
    if(midx){const int top=fy<near;return corner_wall(c,top?1u:3u,top?fx:(u16)~fx,height,x,y,64,64);}
    const int left=fx<near,top=fy<near;
    const unsigned hs=left?0u:2u,vs=top?1u:3u;
    const unsigned a=(top?c-512:c+512)[hs];
    const unsigned b=(left?c-8:c+8)[vs];
    if(!(a|b|c[hs]|c[vs])&&!fullbits[0])return AVP_COLL_SAFE;
    if(corner_outside_solid(a,left==top)||corner_outside_solid(b,left!=top))return AVP_COLL_WALL;
    const u8 lr=corner_wall(c,hs,left?(u16)~fy:fy,height,x,y,64,64);
    if(lr==AVP_COLL_WALL)return lr;
    const u8 tb=corner_wall(c,vs,top?fx:(u16)~fx,height,x,y,64,64);
    return tb==AVP_COLL_WALL?tb:(u8)(lr|tb);
}
