#ifndef AVP_NATIVE_CRY_AAF_SPRITE_H
#define AVP_NATIVE_CRY_AAF_SPRITE_H
#include "native_cry_compositor.h"
#include "jaguar/avp_gpu/hires_alpha_blend.h"
#include <math.h>
#include <float.h>
/* Staged point-sampled producer for the existing R544 host projection.
 * This is not an emulation of Jaguar sprite geometry. No allocation. Each
 * caller owns the surface/validity bytes exclusively during rasterization. */
typedef struct AvpNativeAafColumn { const u8 *pixels; int top,bottom; } AvpNativeAafColumn;
typedef struct AvpNativeAafFrame {
    int left,right,top,bottom;
    unsigned empty_columns,invalid_columns;
    AvpNativeAafColumn column[255];
} AvpNativeAafFrame;
static inline unsigned avp_native_aaf_be16(const u8 *p){return (unsigned)p[0]*256u+p[1];}
static inline uint32_t avp_native_aaf_be32(const u8 *p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static inline int avp_native_aaf_signed(u8 n){return n<128u?(int)n:(int)n-256;}
/* Match R544's bounds semantics, including skipping reversed/truncated
 * columns. A zero offset is absent. Borrow the decoded sheet, no copying. */
static inline int avp_native_aaf_frame(AvpNativeAafFrame *f,const u8 *d,size_t n,unsigned fi){
    if(!f)return 0;
    memset(f,0,sizeof(*f));
    if(!d||n<4u)return 0;
    unsigned frames=avp_native_aaf_be16(d);
    if(!frames||fi>=frames||frames>(n-4u)/4u)return 0;
    size_t fo=avp_native_aaf_be32(d+4u+4u*fi);
    if(fo>n||n-fo<2u)return 0;
    f->left=avp_native_aaf_signed(d[fo]);f->right=avp_native_aaf_signed(d[fo+1u]);
    if(f->right<=f->left)return 0;
    unsigned cols=(unsigned)(f->right-f->left);
    if(cols>(n-fo-2u)/2u)return 0;
    f->top=128;f->bottom=-128;
    for(unsigned c=0;c<cols;c++){
        size_t rel=avp_native_aaf_be16(d+fo+2u+2u*c);
        if(!rel){f->empty_columns++;continue;}
        if(rel<2u+2u*cols||rel>n-fo||n-fo-rel<2u){f->invalid_columns++;continue;}
        const u8 *p=d+fo+rel;
        int t=avp_native_aaf_signed(p[0]),b=avp_native_aaf_signed(p[1]);
        if(b<=t||(size_t)(b-t)>(n-fo-rel-2u)/2u){f->invalid_columns++;continue;}
        f->column[c]=(AvpNativeAafColumn){p+2,t,b};
        if(t<f->top)f->top=t;
        if(b>f->bottom)f->bottom=b;
    }
    return f->bottom>f->top;
}
/* Zero source word is transparent in R544. Nonzero words retain exact
 * provenance regardless of their displayed RGB. No intensity remapping. */
static inline u16 avp_native_aaf_sample(const AvpNativeAafFrame *f,int x,int y,int mirror){
    if(x<f->left||x>=f->right)return 0;
    unsigned c=(unsigned)(mirror?f->right-1-x:x-f->left);
    const AvpNativeAafColumn *col=&f->column[c];
    if(!col->pixels||y<col->top||y>=col->bottom)return 0;
    return (u16)avp_native_aaf_be16(col->pixels+2u*(unsigned)(y-col->top));
}
/* Clipping before conversion avoids undefined floating-to-integer overflow.
 * Depth arrays borrow R544 semantics: full-height z rejection, and optional
 * per-pixel MAZE2 occlusion. Actors remain caller-ordered far to near.
 * Optional coverage records actual writes, not RGB changes. Caller clears it
 * if a per-draw mask is needed. Thermal records are outside this prototype. */
static inline size_t avp_native_aaf_draw(AvpNativeCrySurface *s,unsigned w,unsigned h,
    const AvpNativeAafFrame *f,double cx,double cy,double sx,double sy,int mirror,
    double forward,const double *zbuf,const float *occlusion,u8 *coverage){
    if(!s||!f||!w||!h||h>s->count/w||!isfinite(cx)||!isfinite(cy)||
       !isfinite(sx)||!isfinite(sy)||sx<0.03||sy<0.03||!isfinite(forward)||forward<=0.04)return 0;
    size_t writes=0;
    for(unsigned x=0;x<w;x++){
        double u=floor(((double)x+0.5-cx)/sx);
        if(u<f->left||u>=f->right||(zbuf&&forward>=zbuf[x]))continue;
        unsigned c=(unsigned)(mirror?f->right-1-(int)u:(int)u-f->left);
        const AvpNativeAafColumn *col=&f->column[c];
        if(!col->pixels)continue;
        for(unsigned y=0;y<h;y++){
            double v=floor(((double)y+0.5-cy)/sy);
            if(v<col->top||v>=col->bottom)continue;
            size_t at=(size_t)y*w+x;
            if(occlusion&&occlusion[at]!=FLT_MAX&&(float)forward>=occlusion[at])continue;
            u16 cry=(u16)avp_native_aaf_be16(col->pixels+2u*(unsigned)((int)v-col->top));
            if(!cry)continue;
            avp_native_cry_store(s,at,cry);
            if(coverage)coverage[at]=1u;
            writes++;
        }
    }
    return writes;
}
/* Filtered / HD replacement samples are RGB-only here. Even a same-RGB
 * write invalidates provenance. Alpha zero retains both planes. */
static inline int avp_native_aaf_rgb(AvpNativeCrySurface *s,size_t at,u32 rgb,unsigned alpha,u8 *coverage){
    if(!s||at>=s->count||!alpha)return 0;
    avp_native_cry_store_rgb(s,at,avp_gpu_hires_alpha_blend(avp_native_cry_get_rgb(s,at),rgb,alpha));
    if(coverage)coverage[at]=1u;
    return 1;
}
#endif
