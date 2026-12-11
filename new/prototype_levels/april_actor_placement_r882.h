#ifndef AVP_APRIL_ACTOR_PLACEMENT_R882_H
#define AVP_APRIL_ACTOR_PLACEMENT_R882_H
#include "amp.h"
#include "prototype_levels_r873.h"
/* April ROM $80e566: x/y words are zero-extended and shifted left eight;
 * definition 35 has type 0 and attack selector 1 ($80586e+16).
 * Keep out-of-map source records in the evidence pack, not in live AMP slots.
 * Subsequent simulation uses the existing retail actor modes. */
static inline int avp_april_actor_placement_r882(const unsigned char r[6], AvpAmpPlacement *out){
    unsigned x=avp_proto_be16_r873(r), y=avp_proto_be16_r873(r+2), d=avp_proto_be16_r873(r+4);
    if(x>=0x4000u||y>=0x4000u||!(d<=5u||(d>=11u&&d<=28u)||d==35u))return 0;
    *out=(AvpAmpPlacement){(s16)x,(s16)y,(u16)d};return 1;
}
#endif
