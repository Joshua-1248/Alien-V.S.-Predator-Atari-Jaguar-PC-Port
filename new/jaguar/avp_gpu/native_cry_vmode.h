#ifndef AVP_NATIVE_CRY_VMODE_H
#define AVP_NATIVE_CRY_VMODE_H
#include "native_cry_compositor.h"

/* Terminal presentation stage, not a color producer. The destination must
 * be disjoint from all source planes; native words remain authoritative for
 * future compositing. RGB24 native output combines adjacent TOM words.
 * Window-resolution enhancement deliberately uses co-sited words (R536).
 * VARMOD and direct-24-bit objects are outside this game's staged path. */
static inline u16 avp_native_vmode_word(const AvpNativeCrySurface *s,size_t i,
                                         const u8 *q,size_t n){
    if(avp_native_cry_valid(s,i))return s->words[i];
    const u32 c=s->rgb[i];
    return avp_jaguar_rgb_to_cry_qconv((u8)(c>>16),(u8)(c>>8),(u8)c,q,n);
}
static inline int avp_native_vmode_present(const AvpNativeCrySurface *s,
    unsigned width,unsigned height,u16 vmode,int window_resolution,
    const u8 *q,size_t qsize,u32 *out,size_t capacity){
    const unsigned mode=vmode&6u;
    if(!s||!s->words||!s->valid||!s->rgb||!out||!width||!height||
       (size_t)width>SIZE_MAX/height||(vmode&0x100u)||mode==4u)return 0;
    const size_t count=(size_t)width*height;
    if(count>s->count||count>capacity)return 0;
    if(mode&&(!q||qsize<131072u))return 0;
    if(!mode){
        for(size_t i=0;i<count;i++)out[i]=avp_native_cry_get_rgb(s,i);
        return 1;
    }
    const unsigned full=window_resolution&&width>320u;
    unsigned samples[320],bounds[321];
    const unsigned spans=mode==6u?320u:160u;
    if(!full){
        for(unsigned i=0;i<320u;i++)samples[i]=(unsigned)(((uint64_t)(2u*i+1u)*width)/640u);
        for(unsigned i=0;i<=spans;i++)bounds[i]=(unsigned)(((uint64_t)i*width+spans-1u)/spans);
    }
    for(unsigned y=0;y<height;y++){
        const size_t row=(size_t)y*width;
        if(full){
            for(unsigned x=0;x<width;x++){
                const u16 word=avp_native_vmode_word(s,row+x,q,qsize);
                out[row+x]=mode==6u?avp_jaguar_vmode_rgb16(word):avp_jaguar_vmode_rgb24(word,word);
            }
        }else{
            for(unsigned i=0;i<spans;i++){
                const u16 a=avp_native_vmode_word(s,row+samples[mode==6u?i:2u*i],q,qsize);
                const u32 c=mode==6u?avp_jaguar_vmode_rgb16(a):avp_jaguar_vmode_rgb24(a,avp_native_vmode_word(s,row+samples[2u*i+1u],q,qsize));
                for(unsigned x=bounds[i];x<bounds[i+1u];x++)out[row+x]=c;
            }
        }
    }
    return 1;
}
#endif
