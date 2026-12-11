#ifndef AVP_MICRO_POINT_FLOOR_ROW_H
#define AVP_MICRO_POINT_FLOOR_ROW_H
#include "jaguar/avp_gpu/host_flat_shading.h"
#include "jaguar/avp_gpu/floor_cell_sampling.h"
#include <math.h>
#include <string.h>
/* Optional unfiltered floor/ceiling raster: process the pixels inside one
 * cell as a span. Keep the original repeated double additions (including
 * rounding at cell boundaries), texel truncation, rotation and live map
 * bytes. No geometry or texture samples are cached across rows/frames. */
/* R517: instantiate the original scalar worker separately from the optional
 * high-resolution block worker. A single per-row dispatch keeps the larger
 * high-resolution loop out of the low-resolution worker's instruction stream. */
#define AVP_MICRO_FLOOR_ROW_DECL static inline
#define AVP_MICRO_FLOOR_ROW_NAME avp_micro_point_floor_row_scalar
#define AVP_MICRO_FLOOR_BLOCK_VARIANT 0
#include "point_floor_row_impl.inc"
#undef AVP_MICRO_FLOOR_ROW_DECL
#undef AVP_MICRO_FLOOR_ROW_NAME
#undef AVP_MICRO_FLOOR_BLOCK_VARIANT
#if defined(__linux__) && (defined(__GNUC__) || defined(__clang__))
#define AVP_MICRO_FLOOR_ROW_DECL static __attribute__((noinline))
#define AVP_MICRO_FLOOR_ROW_NAME avp_micro_point_floor_row_block
#define AVP_MICRO_FLOOR_BLOCK_VARIANT 1
#include "point_floor_row_impl.inc"
#undef AVP_MICRO_FLOOR_ROW_DECL
#undef AVP_MICRO_FLOOR_ROW_NAME
#undef AVP_MICRO_FLOOR_BLOCK_VARIANT
#endif
static inline void avp_micro_point_floor_row_impl(u32 *row,unsigned width,
    const u8 *maze,unsigned mw,unsigned mh,unsigned ceiling,
    double wx,double wy,double dx,double dy,
    const AvpGpuRgbImage *const textures[256],const unsigned rotations[256],
    const u8 shades[256],const u32 cry_rgb[65536],int clear_missing)
{
#if defined(__linux__) && (defined(__GNUC__) || defined(__clang__))
    if(width>=1440u && fabs(dx)>=0x1p-32 && fabs(dx)<=0x1p-7 &&
                      fabs(dy)>=0x1p-32 && fabs(dy)<=0x1p-7){
        avp_micro_point_floor_row_block(row,width,maze,mw,mh,ceiling,wx,wy,dx,dy,
            textures,rotations,shades,cry_rgb,clear_missing);
        return;
    }
#endif
    avp_micro_point_floor_row_scalar(row,width,maze,mw,mh,ceiling,wx,wy,dx,dy,
        textures,rotations,shades,cry_rgb,clear_missing);
}
/* The legacy helper retains its skip semantics for callers that already
 * initialized the framebuffer; full-resolution host rendering can instead
 * initialize only holes, so every destination pixel is written exactly once
 * by the floor pass. Row workers own disjoint destination rows. */
static inline void avp_micro_point_floor_row(u32 *row,unsigned width,
    const u8 *maze,unsigned mw,unsigned mh,unsigned ceiling,
    double wx,double wy,double dx,double dy,
    const AvpGpuRgbImage *const textures[256],const unsigned rotations[256],
    const u8 shades[256],const u32 cry_rgb[65536])
{
    avp_micro_point_floor_row_impl(row,width,maze,mw,mh,ceiling,wx,wy,dx,dy,
        textures,rotations,shades,cry_rgb,0);
}
/* This path must only be used when every row is owned by the unfiltered
 * textured floor pass. The caller clears rejected horizon/depth rows. */
static inline int avp_micro_floor_defer_color_clear(unsigned w,unsigned h,
    int micro,int textured,int filtered)
{
    return w>=1280u && h>=720u && micro && textured && !filtered;
}
#endif
