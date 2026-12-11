#ifndef AVP_GL_BILINEAR_R785_H
#define AVP_GL_BILINEAR_R785_H
/* Backend-neutral explicit base-level opaque bilinear record for the GL
 * world shader. Integer neighbors, exact 10-bit weights, no UV float
 * conversion on the GPU. Walls clamp; flats wrap. This is a staging
 * contract, not a replacement for the live nearest AVFL stream. */
#include <stdint.h>
#include <math.h>
#include <limits.h>
#include "jaguar/avp_gpu/world_scene_packet.h"
#define AVP_GL_BILINEAR_MODE_R785 5
#define AVP_GL_BILINEAR_VOID_R785 0xffffffffu
typedef struct AvpGLBilinearR785 { uint32_t x,y,weights,material; } AvpGLBilinearR785;
static inline unsigned avp_gl_bilinear_coord_r785(int x,unsigned n,int wrap){
    if(wrap){int k=x%(int)n;return (unsigned)(k<0?k+(int)n:k);}
    return x<0?0u:(unsigned)x>=n?n-1u:(unsigned)x;
}
static inline int avp_gl_bilinear_axis_r785(double uv,unsigned n,int wrap,uint32_t *pair,unsigned *weight){
    if(!n||n>8192u||!isfinite(uv))return 0;
    const double f=uv*(double)n-0.5,base=floor(f);
    if(!isfinite(base)||base<(double)INT_MIN||base>(double)(INT_MAX-1))return 0;
    const int i=(int)base;
    unsigned a=(unsigned)((f-base)*1024.0+0.5);
    if(a>1024u)a=1024u;
    *pair=avp_gl_bilinear_coord_r785(i,n,wrap)|(avp_gl_bilinear_coord_r785(i+1,n,wrap)<<16u);
    *weight=a;return 1;
}
static inline int avp_gl_bilinear_record_r785(AvpGLBilinearR785 *out,unsigned slot,
        unsigned w,unsigned h,double u,double v,int wrap,int shade){
    AvpGLBilinearR785 r;unsigned wx,wy;
    if(!out||slot>=AVP_WORLD_SCENE_IMAGE_SLOTS||shade<-255||shade>255||
       !avp_gl_bilinear_axis_r785(u,w,wrap,&r.x,&wx)||
       !avp_gl_bilinear_axis_r785(v,h,wrap,&r.y,&wy))return 0;
    r.weights=wx|(wy<<11u);r.material=(slot<<9u)|(unsigned)(shade+255);
    *out=r;return 1;
}
/* R791: lossless GL-only RG32UI transport for <=4096x4096 art.
 * A neighbor is either the same texel, the next texel, or wraps to zero.
 * 12+12 coordinate bits, two duplicate flags, 22 weight bits, 16 material
 * bits. 0xffff material is reserved for void. Keep the full source tape
 * for independent CPU validation and fall back for nonrepresentable data. */
typedef struct AvpGLBilinearCompactR791 { uint32_t a,b; } AvpGLBilinearCompactR791;
static inline int avp_gl_bilinear_compact_r791(const AvpGLBilinearR785 *r,
        unsigned w,unsigned h,AvpGLBilinearCompactR791 *out){
    if(!r||!out)return 0;
    if(r->material==AVP_GL_BILINEAR_VOID_R785){
        *out=(AvpGLBilinearCompactR791){0xfc000000u,0xffc00000u};return 1;
    }
    unsigned x=r->x&65535u,y=r->y&65535u,X=r->x>>16u,Y=r->y>>16u;
    if(!w||!h||w>4096u||h>4096u||x>=w||X>=w||y>=h||Y>=h||
       (X!=x&&X!=(x+1u==w?0u:x+1u))||(Y!=y&&Y!=(y+1u==h?0u:y+1u))||
       (r->weights&2047u)>1024u||(r->weights>>11u)>1024u||
       (r->material>>9u)>=AVP_WORLD_SCENE_IMAGE_SLOTS||(r->material&511u)>510u)return 0;
    out->a=x|(y<<12u)|((unsigned)(X==x)<<24u)|((unsigned)(Y==y)<<25u)|((r->material&63u)<<26u);
    out->b=r->weights|((r->material>>6u)<<22u);return 1;
}
/* Project only base-level, single-tap bilinear floors/ceilings. Ownership
 * is transactional; no filtered stream is accepted by the live AVFL v1 path.
 * Records carry source slots, not colors. Source alpha/visibility still
 * need certification before this can be used for a composed world. */
typedef struct AvpGLFlatBilinearR785 {
    AvpGLBilinearR785 *records;
    size_t count;
    uint32_t source_pixels,source_slots;
    /* Includes transparent/occluded inputs, not just final materials. */
    uint8_t sampled[AVP_WORLD_SCENE_IMAGE_SLOTS];
} AvpGLFlatBilinearR785;
int avp_gl_flat_bilinear_build_r785(const AvpWorldScenePacket *scene,AvpGLFlatBilinearR785 *out);
void avp_gl_flat_bilinear_dispose_r785(AvpGLFlatBilinearR785 *out);
/* Four-neighbor coverage is intentionally conservative. Even a zero-weight
 * transparent neighbor is rejected rather than changing the shader contract. */
static inline int bilinear_coverage_r786(const AvpGpuRgbImage *im,const AvpGLBilinearR785 *r){
    if(!im->alpha)return 255;
    unsigned x0=r->x&65535u,x1=r->x>>16u,y0=r->y&65535u,y1=r->y>>16u;
    size_t a=(size_t)y0*im->width,b=(size_t)y1*im->width;
    unsigned q=im->alpha[a+x0];
    if((q!=0u&&q!=255u)||im->alpha[a+x1]!=q||im->alpha[b+x0]!=q||im->alpha[b+x1]!=q)return -1;
    return (int)q;
}
/* Internal in-place staging operation; the caller must discard on failure. */
int avp_gl_wall_bilinear_overlay_r786(const AvpWorldScenePacket *scene,
    const AvpGpuRgbImage *const *sources,AvpGLFlatBilinearR785 *world);
/* Complete opaque/fully transparent bilinear world staging, R786.
 * Partial coverage is rejected transactionally. Original near-first float
 * depth comparison is used when the scene has occlusion enabled.
 * Not wired into live gameplay; same record layout as R785. */
int avp_gl_world_bilinear_build_r786(const AvpWorldScenePacket *scene,
    const struct AvpAvpGpuState *state,AvpGLFlatBilinearR785 *out);
#endif
