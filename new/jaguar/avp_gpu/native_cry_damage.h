#ifndef AVP_NATIVE_CRY_DAMAGE_H
#define AVP_NATIVE_CRY_DAMAGE_H
#include "native_cry_compositor.h"
#include "pc_video/damage_presentation.h"

/* Staged scene modifier: call AFTER opaque world/actor/weapon objects,
 * BEFORE HUD RMW objects. Preserve native words on exact endpoints.
 * Smooth Presentation is a host RGB interpolation of two independently
 * blended endpoints, not a blend of packed CRY words. A genuine mixed
 * endpoint has no authoritative native CRY word. RGB replacements use
 * the established QCONV adapter. Serial spans only: validity bits share
 * bytes and must not be written by concurrent unaligned spans. */
static inline u32 avp_native_damage_mix(u32 a,u32 z,unsigned w){
    const unsigned iw=256u-w;
    return (((((a>>16)&255u)*iw+((z>>16)&255u)*w+128u)>>8)<<16)|
           (((((a>>8)&255u)*iw+((z>>8)&255u)*w+128u)>>8)<<8)|
           (((a&255u)*iw+(z&255u)*w+128u)>>8);
}
static inline int avp_native_damage_span(AvpNativeCrySurface *s,size_t first,size_t length,
    AvpDamagePresentationBlend b,const u8 *q,size_t n){
    if(!s||!s->rgb||!s->words||!s->valid||b.weight>256u||first>s->count||length>s->count-first)return 0;
    if(b.previous==b.current||b.weight==256u||b.weight==0u){
        const u16 ink=b.weight==0u?b.previous:b.current;
        if(!ink)return 1;
        for(size_t i=first;i<first+length;i++)avp_native_cry_rmw(s,i,ink,q,n,0);
        return 1;
    }
    for(size_t i=first;i<first+length;i++){
        if(avp_native_cry_valid(s,i)){
            const u16 base=s->words[i];
            const u16 a=avp_jaguar_rmw_blend_cry(base,b.previous),z=avp_jaguar_rmw_blend_cry(base,b.current);
            if(a==z)avp_native_cry_store(s,i,a);
            else avp_native_cry_store_rgb(s,i,avp_native_damage_mix(avp_native_cry_rgb(a),avp_native_cry_rgb(z),b.weight));
        }else{
            avp_native_cry_store_rgb(s,i,avp_damage_blend_pixel(s->rgb[i],b,q,n));
        }
    }
    return 1;
}
#endif
