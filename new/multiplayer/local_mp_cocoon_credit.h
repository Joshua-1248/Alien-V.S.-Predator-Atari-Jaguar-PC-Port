#ifndef AVP_LOCAL_MP_COCOON_CREDIT_H
#define AVP_LOCAL_MP_COCOON_CREDIT_H
#include "local_mp_amp_targets.h"
#include "player.h"
extern u32 avp_amp_slot_generation(unsigned slot);

/* Multiplayer-only attribution of the lethal blow to an already stunned
 * Marine. Slot generations prevent credit surviving an AMP allocation reuse. */
typedef struct AvpMpCocoonCredit {
    u32 generation;
    unsigned actor_plus_one;
} AvpMpCocoonCredit;

static inline u32 avp_mp_cocoon_credit_before(const AvpAmp *a,unsigned slot)
{
    return a->creature==AC_HUMAN && a->mode==stun_mode && a->energy>0 &&
        (a->flags&(1u<<AMP_STUN)) ? avp_amp_slot_generation(slot):0u;
}
static inline void avp_mp_cocoon_credit_after(AvpMpCocoonCredit *credit,
    const AvpAmp *a,unsigned slot,u32 before,unsigned actor,int species)
{
    if(before && credit->generation==before) *credit=(AvpMpCocoonCredit){0};
    if(before && before==avp_amp_slot_generation(slot) &&
       a->creature==AC_HUMAN && a->mode==stun_mode && a->energy<=0 &&
       (a->flags&(1u<<AMP_STUN))) {
        credit->generation=before;
        credit->actor_plus_one=species==PT_ALIEN && actor<AVP_LOCAL_MP_MAX_ACTORS ? actor+1u:0u;
    }
}
/* -3: not a tracked cocoon; use the ordinary target policy.
 * -2: tick native cocoon animation without an eligible recipient. */
static inline int avp_mp_cocoon_credit_target(const AvpMpCocoonCredit *credit,
    const AvpAmp *a,u32 generation,AvpMpActorMask present,
    const AvpMpActorNativeState *const actors[AVP_LOCAL_MP_MAX_ACTORS])
{
    if(a->creature!=AC_HUMAN || !(a->mode==stun_death ||
        (a->mode==stun_mode && a->energy<=0)))return -3;
    if(!generation || credit->generation!=generation)return -3;
    if(credit->actor_plus_one && credit->actor_plus_one<=AVP_LOCAL_MP_MAX_ACTORS){
        unsigned p=credit->actor_plus_one-1u;
        const AvpMpActorNativeState *actor=actors[p];
        if((present&AVP_MP_ACTOR_BIT(p)) && actor && actor->player.player_type==PT_ALIEN &&
           actor->player.player_energy>0 && !actor->player.game_over)return (int)p;
    }
    return AVP_MP_AMP_TARGET_NO_COCOON;
}
#endif
