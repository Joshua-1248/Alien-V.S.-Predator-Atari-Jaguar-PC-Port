#ifndef AVP_RGB_CLUT_R578_H
#define AVP_RGB_CLUT_R578_H
#include "native_cry_clut_r577.h"
/* Frame-local, immutable after initialization; raster workers own disjoint
 * RGB spans. Native validity and word planes are deliberately not touched.
 * A zero ink endpoint preserves original RGB instead of round-tripping QCONV. */
typedef struct AvpR578Clut {
    AvpR577Clut previous,current;
    AvpDamagePresentationBlend blend;
} AvpR578Clut;
static inline void avp_r578_init(AvpR578Clut *p,AvpDamagePresentationBlend b){
    p->blend=b;
    avp_r577_clut_init(&p->previous,b.previous);
    avp_r577_clut_init(&p->current,b.current);
}
/* R583: two independent 16-bit lanes carry red and blue. Each lane
 * is at most 255*256+128=65408, so no carry crosses the lane boundary.
 * Green is independent; the original +128 then >>8 rounding is exact. */
static inline u32 avp_r583_rgb_lerp(u32 a,u32 z,unsigned w,unsigned iw){
    const u32 rb=((a&0xff00ffu)*iw+(z&0xff00ffu)*w+0x800080u)>>8;
    const u32 g=((a&0xff00u)*iw+(z&0xff00u)*w+0x8000u)>>8;
    return (rb&0xff00ffu)|(g&0xff00u);
}
static inline void avp_r578_rgb_span(u32 *px,size_t count,const AvpR578Clut *p,
    const u8 *q,const u32 rgb[65536]){
    const AvpDamagePresentationBlend b=p->blend;
    if(b.weight==256u||b.previous==b.current||!b.weight){
        const int prev=!b.weight&&b.previous!=b.current;
        const u16 ink=prev?b.previous:b.current;
        const AvpR577Clut *m=prev?&p->previous:&p->current;
        if(ink)for(size_t i=0;i<count;i++)px[i]=rgb[avp_r577_clut_word(m,avp_micro_damage_base(px[i],q))];
        return;
    }
    const unsigned w=b.weight,iw=256u-w;
    for(size_t i=0;i<count;i++){
        const u32 c=px[i];const u16 base=avp_micro_damage_base(c,q);
        const u32 a=b.previous?rgb[avp_r577_clut_word(&p->previous,base)]:c;
        const u32 z=b.current?rgb[avp_r577_clut_word(&p->current,base)]:c;
        px[i]=avp_r583_rgb_lerp(a,z,w,iw);
    }
}
#endif
