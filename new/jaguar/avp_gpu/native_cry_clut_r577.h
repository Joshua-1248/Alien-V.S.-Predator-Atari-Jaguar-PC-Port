#ifndef AVP_NATIVE_CRY_CLUT_R577_H
#define AVP_NATIVE_CRY_CLUT_R577_H
#include "native_cry_compositor.h"
#include "../../game_micro_optimization/damage_clut_fast.h"
/* CRY RMW saturates its two chroma nibbles and intensity independently.
 * Derive a 1 KiB frame-local split map from the existing authoritative
 * adapter. No persistent cache, ROM identity assumption or validity writes. */
typedef struct AvpR577Clut { u16 chroma[256], intensity[256]; } AvpR577Clut;
static inline void avp_r577_clut_init(AvpR577Clut *m,u16 ink){
    for(unsigned i=0;i<256u;i++){
        m->chroma[i]=avp_jaguar_rmw_blend_cry((u16)(i<<8),ink)&0xff00u;
        m->intensity[i]=avp_jaguar_rmw_blend_cry((u16)i,ink)&255u;
    }
}
static inline u16 avp_r577_clut_word(const AvpR577Clut *m,u16 w){
    return (u16)(m->chroma[w>>8]|m->intensity[w&255u]);
}
static inline void avp_r577_clut_native_pixel(AvpNativeCrySurface *s,size_t i,
    const AvpR577Clut *m,const u32 rgb[65536]){
    const u16 word=avp_r577_clut_word(m,s->words[i]);
    s->words[i]=word;s->rgb[i]=rgb[word];
}
static inline void avp_r579_native_clut_span(AvpNativeCrySurface *s,size_t i,size_t end,
    const AvpR577Clut *m,const u8 *q,const u32 rgb[65536]){
    /* Validity is read-only. Row jobs have disjoint RGB and word writes. */
    for(;i<end && (i&7u);i++){
        if(avp_native_cry_valid(s,i))avp_r577_clut_native_pixel(s,i,m,rgb);
        else s->rgb[i]=rgb[avp_r577_clut_word(m,avp_micro_damage_base(s->rgb[i],q))];
    }
    for(;end-i>=8u;i+=8u){
        const unsigned mask=s->valid[i/8u];
        if(mask==255u){
            for(unsigned j=0;j<8u;j++)avp_r577_clut_native_pixel(s,i+j,m,rgb);
        }else if(!mask){
            for(unsigned j=0;j<8u;j++)s->rgb[i+j]=rgb[avp_r577_clut_word(m,avp_micro_damage_base(s->rgb[i+j],q))];
        }else{
            for(unsigned j=0;j<8u;j++){
                if(mask&(1u<<j))avp_r577_clut_native_pixel(s,i+j,m,rgb);
                else s->rgb[i+j]=rgb[avp_r577_clut_word(m,avp_micro_damage_base(s->rgb[i+j],q))];
            }
        }
    }
    for(;i<end;i++){
        if(avp_native_cry_valid(s,i))avp_r577_clut_native_pixel(s,i,m,rgb);
        else s->rgb[i]=rgb[avp_r577_clut_word(m,avp_micro_damage_base(s->rgb[i],q))];
    }
}
static inline void avp_r577_native_clut(AvpNativeCrySurface *s,u16 ink,
    const u8 *q,const u32 rgb[65536]){
    if(!ink)return;
    AvpR577Clut m;avp_r577_clut_init(&m,ink);
    avp_r579_native_clut_span(s,0,s->count,&m,q,rgb);
}
#endif
