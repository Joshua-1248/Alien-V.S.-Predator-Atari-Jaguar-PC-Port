#ifndef AVP_NATIVE_CRY_LIVE_R557_H
#define AVP_NATIVE_CRY_LIVE_R557_H
#include "native_cry_compositor.h"
#define AVP_R557_COUNT (320u*228u)
typedef struct AvpR557Frame {
    AvpNativeCrySurface surface;
    u16 words[AVP_R557_COUNT];
    u8 valid[AVP_R557_COUNT/8u];
} AvpR557Frame;
static inline AvpNativeCrySurface *avp_r557_frame_begin(AvpR557Frame *f,u32 *rgb){
    f->surface=(AvpNativeCrySurface){rgb,f->words,f->valid,AVP_R557_COUNT};
    avp_native_cry_begin(&f->surface);return &f->surface;
}
static inline void avp_r557_store(AvpNativeCrySurface *s,size_t i,u16 word,const u32 table[65536]){
    avp_native_cry_store(s,i,word);s->rgb[i]=table[word];
}
static inline void avp_r557_blend(AvpNativeCrySurface *s,size_t i,u16 ink,const u32 table[65536]){
    /* All callers have already established authoritative native coverage. */
    if(ink){const u16 word=avp_jaguar_rmw_blend_cry(s->words[i],ink);
        s->words[i]=word;s->rgb[i]=table[word];}
}
/* Distinguish authoritative covered writes from legacy RGB coverage.
 * FF = untouched, FE = a native producer wrote a word, 00 = RGB-only.
 * This marker is local to the actor/weapon pass, never presented. */
static inline void avp_r558_store_covered(AvpNativeCrySurface *s,size_t i,u16 word,const u32 table[65536]){
    avp_r557_store(s,i,word,table);s->rgb[i]|=0xfe000000u;
}
static inline void avp_r557_resolve_rgb_writes(AvpNativeCrySurface *s){
    /* R561: resolve one complete validity byte at a time. The common
     * FF/FE marker group needs no validity-plane write at all. RGB masking
     * is independent of the coverage decision and can auto-vectorize.
     * No alignment or optional instruction-set requirement. */
    size_t i=0;
    for(;s->count-i>=8u;i+=8u){
        u32 *p=s->rgb+i;
        const u32 common=p[0]&p[1]&p[2]&p[3]&p[4]&p[5]&p[6]&p[7];
        if((common&0xfe000000u)!=0xfe000000u){
            unsigned keep=0;
            for(unsigned j=0;j<8u;j++)keep|=((p[j]>>24)>=254u)?1u<<j:0u;
            s->valid[i/8u]&=(u8)keep;
        }
        for(unsigned j=0;j<8u;j++)p[j]&=0xffffffu;
    }
    for(;i<s->count;i++){
        if((s->rgb[i]>>24)<254u)avp_native_cry_set_valid(s,i,0);
        s->rgb[i]&=0xffffffu;
    }
}
#endif
