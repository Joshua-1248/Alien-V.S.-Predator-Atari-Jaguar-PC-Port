#ifndef AVP_APRIL_ACTOR_STATS_R883_H
#define AVP_APRIL_ACTOR_STATS_R883_H
#include "amp.h"
#include "prototype_access_r878.h"
/* April 1994 secondary templates at ROM offsets 0x380e..0x38ee.
 * The original $80e566 initializer copies energy/oldenergy at actor
 * offsets 0x26/0x28, both 100 for these living enemy definitions.
 * Retain host AI mode, flags and timer semantics. Do not reinterpret
 * prototype pointer values as native host pointers or numerical timers.
 * The shared egg AI uses ldir as a damage-detection baseline. */
static inline int avp_april_enemy_def_r883(unsigned def){
    return def<=5u||(def>=29u&&def<=37u);
}
/* Separate April compatibility bank. Health is ROM-verified; other fields
 * are explicit shared-engine compatibility values pending native AI recovery. */
#define R884_HV ((s16)((0x1a00*85)/100))
#define R884_PV ((s16)((0x2200*85)/100))
#define R884_K ((u16)(1u<<AMP_KILLABLE))
#define R884_M ((u16)((1u<<AMP_MOTION)|R884_K))
#define R884_T(c,o,seq,v,ld,x,f) {NULL,c,o,seq,0,0,0,v,v,ld,x,0,100,100,f,0,0}
static const AvpAmpTemplate avp_april_living_templates_r884[38]={
[0]=R884_T(AC_ALIEN,0,AS_RUN,R884_HV,0,0,R884_M),
[1]=R884_T(AC_PREDATOR,0,AS_RUN,R884_PV,0,0,R884_M),
[2]=R884_T(AC_HUMAN,0,AS_RUN,R884_HV,0,0,R884_M),
[3]=R884_T(AC_EGG,0,AS_STAND,0,100,0,R884_K),
[4]=R884_T(AC_FACEHUG,0,AS_RUN,R884_HV,0,0,R884_M),
[5]=R884_T(AC_ACRAWL,0,AS_RUN,R884_HV,0,0,R884_M),
[29]=R884_T(AC_ALIEN,0,AS_RUN,R884_HV,0,0,R884_M),
[30]=R884_T(AC_PREDATOR,0,AS_RUN,R884_PV,0,0,R884_M),
[31]=R884_T(AC_HUMAN,0,AS_RUN,R884_HV,0,0,R884_M),
[32]=R884_T(AC_ALIEN,0,AS_RUN,R884_HV,0,0,R884_M),
[33]=R884_T(AC_PREDATOR,0,AS_RUN,R884_PV,0,0,R884_M),
[34]=R884_T(AC_HUMAN,2,AS_RUN,R884_HV,0,0,R884_M),
[35]=R884_T(AC_ALIEN,0,AS_RUN,R884_HV,0,1,R884_M),
[36]=R884_T(AC_ALIEN,0,AS_RUN,R884_HV,0,3,R884_M),
[37]=R884_T(AC_ALIEN,0,AS_RUN,R884_HV,0,2,R884_M)};
#undef R884_T
#undef R884_HV
#undef R884_PV
#undef R884_K
#undef R884_M
static inline const AvpAmpTemplate *avp_prototype_actor_template_r884(unsigned def,const AvpAmpTemplate *fallback){
    if(avp_prototype_actor_group_r884()==1&&avp_april_enemy_def_r883(def))return &avp_april_living_templates_r884[def];
    return fallback;
}
static inline int avp_marine_base_health_r883(void){return avp_prototype_actor_group_r884()==1?100:50;}
#endif
