#ifndef AVP_AUTOMAP_GPU_GLYPH_R839_H
#define AVP_AUTOMAP_GPU_GLYPH_R839_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
/* CPU submits native positions and glyph IDs; tile bins only index glyph
 * bounding boxes. No CPU ink raster. GPU samples the original 5x7 masks. */
enum { AVP_MAP_GLYPH_MAGIC_R839=0x839u, AVP_MAP_GLYPH_DOT_R839=6,
       AVP_MAP_GLYPH_MAX_TILES_R839=40*29 };
static const uint8_t avp_map_glyph_rows_r839[6][7]={
    {14,17,17,31,17,17,17},{14,17,17,17,21,18,13},
    {31,16,16,30,16,16,16},{31,16,16,30,16,16,31},
    {17,27,21,21,17,17,17},{30,17,17,30,16,16,16}};
static inline uint32_t avp_map_glyph_pack_r839(int x,int y,unsigned type){
    return (uint32_t)(x+8)|((uint32_t)(y+8)<<10u)|(type<<20u);
}
static inline int avp_map_glyph_x_r839(uint32_t c){return (int)(c&1023u)-8;}
static inline int avp_map_glyph_y_r839(uint32_t c){return (int)((c>>10u)&1023u)-8;}
static inline unsigned avp_map_glyph_type_r839(uint32_t c){return c>>20u;}
static inline int avp_map_glyph_hit_r839(uint32_t c,unsigned x,unsigned y){
    const unsigned dx=(unsigned)((int)x-avp_map_glyph_x_r839(c)),dy=(unsigned)((int)y-avp_map_glyph_y_r839(c));
    const unsigned type=avp_map_glyph_type_r839(c);
    if(type==AVP_MAP_GLYPH_DOT_R839)return dx<2u&&dy<2u;
    return type<6u&&dx<5u&&dy<7u&&((avp_map_glyph_rows_r839[type][dy]>>(4u-dx))&1u);
}
/* Return the intersected tile rectangle (exclusive end). Glyphs are <=8
 * pixels in both axes, so at most four bins per command. */
static inline int avp_map_glyph_bins_r839(uint32_t c,unsigned w,unsigned h,unsigned b[4]){
    int x=avp_map_glyph_x_r839(c),y=avp_map_glyph_y_r839(c);
    int dot=avp_map_glyph_type_r839(c)==AVP_MAP_GLYPH_DOT_R839;
    int x1=x+(dot?2:5),y1=y+(dot?2:7);
    if(x1<=0||y1<=0||x>=(int)w||y>=(int)h)return 0;
    if(x<0)x=0;
    if(y<0)y=0;
    if(x1>(int)w)x1=(int)w;
    if(y1>(int)h)y1=(int)h;
    b[0]=(unsigned)x/8u;b[1]=(unsigned)y/8u;b[2]=((unsigned)x1+7u)/8u;b[3]=((unsigned)y1+7u)/8u;
    return 1;
}
/* Header words 8/9 signal the format and number of tile columns. The
 * directory holds absolute packet offsets and counts. */
static inline size_t avp_map_glyph_build_r839(uint32_t *p,size_t cap,size_t base,unsigned w,unsigned h,const uint32_t *cmd,size_t n){
    const unsigned cols=(w+7u)/8u,rows=(h+7u)/8u,tiles=cols*rows;
    if(!tiles||tiles>AVP_MAP_GLYPH_MAX_TILES_R839||base+2u*tiles>cap)return 0;
    uint32_t *dir=p+base;memset(dir,0,2u*tiles*sizeof(*dir));
    for(size_t i=0;i<n;i++){unsigned b[4];if(!avp_map_glyph_bins_r839(cmd[i],w,h,b))continue;
        for(unsigned y=b[1];y<b[3];y++)for(unsigned x=b[0];x<b[2];x++)dir[2u*(y*cols+x)+1u]++;}
    size_t end=base+2u*tiles;
    for(unsigned i=0;i<tiles;i++){dir[2u*i]=(uint32_t)end;end+=dir[2u*i+1u];dir[2u*i+1u]=0;}
    size_t padded=(end+511u)/512u*512u;if(padded>cap)return 0;
    for(size_t i=0;i<n;i++){unsigned b[4];if(!avp_map_glyph_bins_r839(cmd[i],w,h,b))continue;
        for(unsigned y=b[1];y<b[3];y++)for(unsigned x=b[0];x<b[2];x++){uint32_t *d=dir+2u*(y*cols+x);p[d[0]+d[1]++]=cmd[i];}}
    memset(p+end,0,(padded-end)*sizeof(*p));p[8]=AVP_MAP_GLYPH_MAGIC_R839;p[9]=cols;return padded;
}
static inline unsigned avp_map_glyph_count_r839(const uint32_t *p,size_t base,unsigned x,unsigned y){
    const uint32_t *d=p+base+2u*((y/8u)*p[9]+x/8u);unsigned hits=0;
    for(unsigned i=0;i<d[1];i++)hits+=(unsigned)avp_map_glyph_hit_r839(p[d[0]+i],x,y);
    return hits;
}
#endif
