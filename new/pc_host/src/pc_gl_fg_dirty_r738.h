/* R738: exact dirty bounds for a same-size, same-origin foreground upload.
 * No padding reads, no RGB/alpha masking, no source mutation. */
#ifndef AVP_GL_FG_DIRTY_R738_H
#define AVP_GL_FG_DIRTY_R738_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
static inline void avp_gl_fg_dirty_strided_r758(const uint32_t *old,const uint32_t *src,
    unsigned w,unsigned h,unsigned old_stride,unsigned stride,unsigned *x0,unsigned *y0,unsigned *x1,unsigned *y1)
{
    unsigned l=w,t=0,r=0,b=h;
    if(!w||!h){*x0=w;*y0=h;*x1=*y1=0;return;}
    /* R756: establish vertical bounds from both ends. Once these are
     * known, pixels inside the horizontal bounds cannot affect the result. */
    const size_t row=(size_t)w*sizeof(*old);
    while(t<h&&!memcmp(old+(size_t)t*old_stride,src+(size_t)t*stride,row))++t;
    if(t==h){*x0=w;*y0=h;*x1=*y1=0;return;}
    while(b>t+1u&&!memcmp(old+(size_t)(b-1u)*old_stride,src+(size_t)(b-1u)*stride,row))--b;
    for(unsigned y=t;y<b&&(l||r<w);y++){
        const uint32_t *a=old+(size_t)y*old_stride,*s=src+(size_t)y*stride;
        if(l&&memcmp(a,s,(size_t)l*sizeof(*a))){
            unsigned i=0;
            while(l-i>=16u&&!memcmp(a+i,s+i,16u*sizeof(*a)))i+=16u;
            while(i<l&&a[i]==s[i])i++;
            l=i;
        }
        if(r<w&&memcmp(a+r,s+r,(size_t)(w-r)*sizeof(*a))){
            unsigned i=w;
            while(i-r>=16u&&!memcmp(a+i-16u,s+i-16u,16u*sizeof(*a)))i-=16u;
            while(i>r&&a[i-1u]==s[i-1u])i--;
            r=i;
        }
    }
    *x0=l;*y0=t;*x1=r;*y1=b;
}
static inline void avp_gl_fg_dirty_r738(const uint32_t *old,const uint32_t *src,
    unsigned w,unsigned h,unsigned stride,unsigned *x0,unsigned *y0,unsigned *x1,unsigned *y1)
{
    avp_gl_fg_dirty_strided_r758(old,src,w,h,w,stride,x0,y0,x1,y1);
}
/* R762: contiguous source art needs only one pass over unchanged row
 * groups. Skip full groups from either end before refining exact bounds.
 * Unlike the strided foreground path, no padding is included. */
static inline void avp_gl_art_dirty_r762(const uint32_t *old,const uint32_t *src,
    unsigned w,unsigned h,unsigned *x0,unsigned *y0,unsigned *x1,unsigned *y1){
    if(!w||!h){*x0=w;*y0=h;*x1=*y1=0;return;}
    const size_t row=(size_t)w*sizeof(*old);
    if((size_t)h*row<=65536u){
        if(!memcmp(old,src,(size_t)h*row)){*x0=w;*y0=h;*x1=*y1=0;return;}
        avp_gl_fg_dirty_r738(old,src,w,h,w,x0,y0,x1,y1);return;
    }
    unsigned group=(unsigned)(65536u/row);
    if(!group)group=1;
    unsigned t=0,b=h;
    while(t<h){
        const unsigned n=h-t<group?h-t:group;
        if(memcmp(old+(size_t)t*w,src+(size_t)t*w,(size_t)n*row))break;
        t+=n;
    }
    if(t==h){*x0=w;*y0=h;*x1=*y1=0;return;}
    while(b-t>group){
        if(memcmp(old+(size_t)(b-group)*w,src+(size_t)(b-group)*w,(size_t)group*row))break;
        b-=group;
    }
    avp_gl_fg_dirty_r738(old+(size_t)t*w,src+(size_t)t*w,w,b-t,w,x0,y0,x1,y1);
    *y0+=t;*y1+=t;
}
/* R758: old snapshot covers only its previous box. Every newly exposed
 * pixel is unknown (including transparent holes); compare the intersection
 * exactly. Output is relative to the new box, not the full texture. */
typedef struct {unsigned x0,y0,x1,y1;} AvpGLDirtyBoxR758;
static inline void avp_gl_fg_union_r758(AvpGLDirtyBoxR758 *d,unsigned x0,unsigned y0,unsigned x1,unsigned y1){
    if(x0>=x1||y0>=y1)return;
    if(x0<d->x0)d->x0=x0;
    if(y0<d->y0)d->y0=y0;
    if(x1>d->x1)d->x1=x1;
    if(y1>d->y1)d->y1=y1;
}
static inline AvpGLDirtyBoxR758 avp_gl_fg_moved_r758(const uint32_t *old,AvpGLDirtyBoxR758 a,
    const uint32_t *src,unsigned stride,AvpGLDirtyBoxR758 b){
    const unsigned w=b.x1-b.x0,h=b.y1-b.y0;
    const unsigned ix0=a.x0>b.x0?a.x0:b.x0,iy0=a.y0>b.y0?a.y0:b.y0;
    const unsigned ix1=a.x1<b.x1?a.x1:b.x1,iy1=a.y1<b.y1?a.y1:b.y1;
    if(ix0>=ix1||iy0>=iy1)return (AvpGLDirtyBoxR758){0,0,w,h};
    const unsigned l=ix0-b.x0,t=iy0-b.y0,r=ix1-b.x0,z=iy1-b.y0;
    AvpGLDirtyBoxR758 d={w,h,0,0};
    avp_gl_fg_union_r758(&d,0,0,w,t);
    avp_gl_fg_union_r758(&d,0,z,w,h);
    avp_gl_fg_union_r758(&d,0,t,l,z);
    avp_gl_fg_union_r758(&d,r,t,w,z);
    if(d.x0==0&&d.y0==0&&d.x1==w&&d.y1==h)return d;
    const unsigned aw=a.x1-a.x0;
    /* R760: newly exposed full-width rows already determine both horizontal
     * bounds. Only overlap rows outside the dirty vertical interval can
     * expand it. Avoid scanning the interior or locating individual pixels. */
    if(d.x0==0&&d.x1==w){
        const size_t row=(size_t)(r-l)*sizeof(*old);
        const uint32_t *base=old+(size_t)(iy0-a.y0)*aw+ix0-a.x0;
        for(unsigned y=t;y<z&&y<d.y0;y++){
            if(memcmp(base+(size_t)(y-t)*aw,src+(size_t)y*stride+l,row)){
                d.y0=y;break;
            }
        }
        for(unsigned y=z;y>t&&y>d.y1;--y){
            if(memcmp(base+(size_t)(y-1u-t)*aw,src+(size_t)(y-1u)*stride+l,row)){
                d.y1=y;break;
            }
        }
        return d;
    }
    /* Full-height exposure similarly fixes the vertical interval. Scan
     * only the columns capable of expanding the current horizontal bounds. */
    if(d.y0==0&&d.y1==h){
        const uint32_t *base=old+(size_t)(iy0-a.y0)*aw+ix0-a.x0;
        for(unsigned y=t;y<z&&(d.x0>l||d.x1<r);y++){
            const uint32_t *a_row=base+(size_t)(y-t)*aw;
            const uint32_t *b_row=src+(size_t)y*stride+l;
            if(d.x0>l&&memcmp(a_row,b_row,(size_t)(d.x0-l)*sizeof(*old))){
                unsigned i=0,limit=d.x0-l;
                while(limit-i>=16u&&!memcmp(a_row+i,b_row+i,16u*sizeof(*old)))i+=16u;
                while(i<limit&&a_row[i]==b_row[i])++i;
                d.x0=l+i;
            }
            if(d.x1<r&&memcmp(a_row+d.x1-l,b_row+d.x1-l,(size_t)(r-d.x1)*sizeof(*old))){
                unsigned i=r-l,limit=d.x1-l;
                while(i-limit>=16u&&!memcmp(a_row+i-16u,b_row+i-16u,16u*sizeof(*old)))i-=16u;
                while(i>limit&&a_row[i-1u]==b_row[i-1u])--i;
                d.x1=l+i;
            }
        }
        return d;
    }
    unsigned x0,y0,x1,y1;
    avp_gl_fg_dirty_strided_r758(old+(size_t)(iy0-a.y0)*aw+ix0-a.x0,
        src+(size_t)t*stride+l,r-l,z-t,aw,stride,&x0,&y0,&x1,&y1);
    if(x1)avp_gl_fg_union_r758(&d,l+x0,t+y0,l+x1,t+y1);
    return d;
}
/* R759: changing only the bottom edge preserves the packed snapshot's
 * coordinate mapping and row stride. A successful upload updates only its
 * dirty rectangle; shrinking unchanged rows needs no snapshot writes. */
static inline int avp_gl_fg_snapshot_layout_r759(int valid,AvpGLDirtyBoxR758 a,AvpGLDirtyBoxR758 b){
    return valid&&a.x0==b.x0&&a.x1==b.x1&&a.y0==b.y0;
}
static inline size_t avp_gl_fg_snapshot_copy_r759(uint32_t *dst,const uint32_t *src,
    unsigned w,unsigned h,unsigned stride,int same_layout,AvpGLDirtyBoxR758 d){
    if(!same_layout)d=(AvpGLDirtyBoxR758){0,0,w,h};
    if(!d.x1)return 0;
    const size_t bytes=(size_t)(d.x1-d.x0)*sizeof(*dst);
    /* R773: contiguous full-width rows require only one snapshot copy. */
    if(d.x0==0&&d.x1==w&&stride==w)memcpy(dst+(size_t)d.y0*w,src+(size_t)d.y0*w,bytes*(d.y1-d.y0));
    else for(unsigned y=d.y0;y<d.y1;y++)memcpy(dst+(size_t)y*w+d.x0,src+(size_t)y*stride+d.x0,bytes);
    return bytes*(d.y1-d.y0);
}
#endif
