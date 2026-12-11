#ifndef AVP_ACTOR_HEAT_R606_H
#define AVP_ACTOR_HEAT_R606_H
#include "jaguar/avp_gpu/thermal_vision.h"
#include <math.h>
/* Actor-local coefficients: distance, living state and species are invariant
 * within a sprite draw. Keep the original pixel arithmetic and rounding. */
typedef struct AvpActorHeatR606 {
    double temperature, transmission;
    int cinematic;
} AvpActorHeatR606;
static inline AvpActorHeatR606 avp_actor_heat_prepare_r606(const AvpAmp *a,
    double distance,unsigned style)
{
    AvpActorHeatR606 p={0.0,0.0,0};
    if(!avp_thermal_is_living(a)||!isfinite(distance))return p;
    p.cinematic=style==AVP_VISION_ENHANCED_THERMAL||style==AVP_VISION_ENHANCED_INFRARED;
    switch(a->creature){
    case AC_HUMAN:p.temperature=p.cinematic?247.0:244.0;break;
    case AC_PREDATOR:p.temperature=p.cinematic?235.0:234.0;break;
    case AC_AQUEEN:p.temperature=p.cinematic?227.0:210.0;break;
    case AC_ALIEN:case AC_ACRAWL:p.temperature=p.cinematic?224.0:196.0;break;
    case AC_FACEHUG:p.temperature=p.cinematic?230.0:202.0;break;
    case AC_EGG:p.temperature=p.cinematic?137.0:135.0;break;
    case AC_COCOON:p.temperature=p.cinematic?164.0:145.0;break;
    default:return p;
    }
    if(distance<1.0)distance=1.0;
    p.transmission=p.cinematic?exp(-0.21*fmax(0.0,distance-3.5)):
        exp(-0.075*(distance-1.0));
    return p;
}
static inline unsigned avp_actor_heat_sample_r606(AvpActorHeatR606 p,u32 rgb)
{
    if(!p.temperature)return 0u;
    const unsigned r=(rgb>>16)&255u,g=(rgb>>8)&255u,b=rgb&255u;
    const double luma=(0.299*r+0.587*g+0.114*b)/255.0;
    double signal;
    if(p.cinematic){
        const double texture=0.34+0.66*sqrt(luma);
        signal=5.0+(p.temperature*texture-5.0)*p.transmission;
    }else{
        const double texture=0.80+0.20*luma;
        signal=18.0+(p.temperature*texture-18.0)*p.transmission;
    }
    if(signal>254.0)signal=254.0;
    if(signal<1.0)signal=1.0;
    return (unsigned)(signal+0.5);
}
#endif
