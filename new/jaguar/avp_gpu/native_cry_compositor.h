#ifndef AVP_NATIVE_CRY_COMPOSITOR_H
#define AVP_NATIVE_CRY_COMPOSITOR_H
#include "jaguar/cry.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* Experimental native surface. The owner supplies all buffers; no allocation,
 * globals, or inferred inverse-RGB mapping. Valid bits identify authoritative
 * CRY words, including word zero. RGB is authoritative only for invalid bits.
 * Publish before passing RGB to an external consumer; invalidate any pixels
 * that consumer writes. Not yet wired to the production renderer. */
typedef struct AvpNativeCrySurface {
    u32 *rgb;
    u16 *words;
    u8 *valid;
    size_t count;
} AvpNativeCrySurface;
static inline size_t avp_native_cry_valid_bytes(size_t n){return n/8u+(n%8u!=0u);}
static inline int avp_native_cry_valid(const AvpNativeCrySurface *s,size_t i){return (s->valid[i/8u]>>(i%8u))&1u;}
static inline void avp_native_cry_set_valid(AvpNativeCrySurface *s,size_t i,int valid){
    const u8 mask=(u8)(1u<<(i%8u));
    if(valid)s->valid[i/8u]|=mask;else s->valid[i/8u]&=(u8)~mask;
}
/* Existing RGB plane contents remain authoritative until an exact store. */
static inline void avp_native_cry_begin(AvpNativeCrySurface *s){memset(s->valid,0,avp_native_cry_valid_bytes(s->count));}
static inline u32 avp_native_cry_rgb(u16 word){
    u8 r,g,b;avp_jaguar_cry16_to_rgb(word,&r,&g,&b);
    return ((u32)r<<16)|((u32)g<<8)|b;
}
static inline u32 avp_native_cry_get_rgb(const AvpNativeCrySurface *s,size_t i){
    return avp_native_cry_valid(s,i)?avp_native_cry_rgb(s->words[i]):s->rgb[i];
}
static inline void avp_native_cry_store(AvpNativeCrySurface *s,size_t i,u16 word){
    s->words[i]=word;avp_native_cry_set_valid(s,i,1);
}
static inline void avp_native_cry_store_rgb(AvpNativeCrySurface *s,size_t i,u32 rgb){
    s->rgb[i]=rgb;avp_native_cry_set_valid(s,i,0);
}
static inline void avp_native_cry_rmw(AvpNativeCrySurface *s,size_t i,u16 ink,const u8 *q,size_t qsize,int fixed_hue){
    if(!ink)return;
    if(!fixed_hue&&avp_native_cry_valid(s,i)){
        s->words[i]=avp_jaguar_rmw_blend_cry(s->words[i],ink);
    }else{
        const u32 bg=avp_native_cry_get_rgb(s,i);
        if(!q||qsize<131072u)return;
        const u32 out=fixed_hue?avp_jaguar_rmw_fixed_hue_xrgb8888(bg,ink,q,qsize):avp_jaguar_rmw_xrgb8888(bg,ink,q,qsize);
        avp_native_cry_store_rgb(s,i,out);
    }
}
/* OP-style logical-zero transparency, before palette lookup. Returns whether
 * the source covers this pixel, independent of whether the value changes.
 * Caller supplies an already-resolved palette for indexed objects (NULL for
 * direct 16-bit objects), and a valid in-range raw source index. */
static inline int avp_native_cry_object_pixel(AvpNativeCrySurface *s,size_t i,u16 raw,const u16 *palette,int trans,int rmw,const u8 *q,size_t qsize,int fixed_hue){
    if(trans&&!raw)return 0;
    const u16 word=palette?palette[raw]:raw;
    if(rmw)avp_native_cry_rmw(s,i,word,q,qsize,fixed_hue);else avp_native_cry_store(s,i,word);
    return 1;
}
/* Publish only authoritative CRY pixels. Keep validity for subsequent native
 * operations; external RGB writers must call invalidate on the written span. */
static inline void avp_native_cry_publish(AvpNativeCrySurface *s){
    for(size_t i=0;i<s->count;i++)if(avp_native_cry_valid(s,i))s->rgb[i]=avp_native_cry_rgb(s->words[i]);
}
static inline void avp_native_cry_invalidate(AvpNativeCrySurface *s,size_t first,size_t length){
    if(first>=s->count)return;
    if(length>s->count-first)length=s->count-first;
    for(size_t i=first;i<first+length;i++)avp_native_cry_set_valid(s,i,0);
}
#endif
