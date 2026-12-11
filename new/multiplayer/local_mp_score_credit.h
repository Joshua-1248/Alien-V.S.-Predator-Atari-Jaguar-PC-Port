#ifndef AVP_LOCAL_MP_SCORE_CREDIT_H
#define AVP_LOCAL_MP_SCORE_CREDIT_H
#include "local_mp_cocoon_credit.h"
/* Credit is per world and actual AMP allocation, never the AI target. */
typedef struct AvpMpScoreCredit {
    u32 generation;
    unsigned actor_plus_one;
    s16 species;
} AvpMpScoreCredit;
static inline u32 avp_mp_score_credit_before(const AvpAmp *a,unsigned slot)
{
    return a->energy>0 && (a->flags&(1u<<AMP_KILLABLE)) &&
        !(a->flags&(1u<<AMP_DEAD)) ? avp_amp_slot_generation(slot):0u;
}
static inline void avp_mp_score_credit_after(AvpMpScoreCredit *c,
    const AvpAmp *a,unsigned slot,u32 before,unsigned actor,s16 species)
{
    if(before && c->generation==before)*c=(AvpMpScoreCredit){0};
    if(before && before==avp_amp_slot_generation(slot) && a->energy<=0 &&
       (a->flags&(1u<<AMP_PHIT)) && actor<AVP_LOCAL_MP_MAX_ACTORS)
        *c=(AvpMpScoreCredit){before,actor+1u,species};
}
/* Launch ownership survives the shooter changing worlds or species. The
 * generation is checked at the start of each native projectile mode, before
 * that mode can release/reuse the projectile. Only tracked modes scan AMPs. */
typedef struct AvpMpDelayedScoreWatch {
    AvpMpScoreCredit source;
    u32 before[AVP_NUM_AMPS];
} AvpMpDelayedScoreWatch;
static inline int avp_mp_score_credit_matches(const AvpMpScoreCredit *c,u32 generation)
{
    return generation && c->generation==generation && c->actor_plus_one &&
        c->actor_plus_one<=AVP_LOCAL_MP_MAX_ACTORS;
}
static inline void avp_mp_projectile_credit_register(AvpMpScoreCredit *c,
    unsigned slot,unsigned actor,s16 species)
{
    if(slot>=AVP_NUM_AMPS || actor>=AVP_LOCAL_MP_MAX_ACTORS)return;
    *c=(AvpMpScoreCredit){avp_amp_slot_generation(slot),actor+1u,species};
}
static inline void avp_mp_delayed_score_begin(AvpMpDelayedScoreWatch *w,
    const AvpMpScoreCredit *source,unsigned slot,const AvpAmp *amps)
{
    w->source=(AvpMpScoreCredit){0};
    if(slot>=AVP_NUM_AMPS || !source ||
       !avp_mp_score_credit_matches(source,avp_amp_slot_generation(slot)))return;
    w->source=*source;
    for(unsigned i=0;i<AVP_NUM_AMPS;i++)
        w->before[i]=avp_mp_score_credit_before(&amps[i],i);
}
static inline void avp_mp_delayed_score_end(AvpMpDelayedScoreWatch *w,
    AvpMpScoreCredit *credits,const AvpAmp *amps)
{
    if(!w->source.actor_plus_one)return;
    for(unsigned i=0;i<AVP_NUM_AMPS;i++)
        avp_mp_score_credit_after(&credits[i],&amps[i],i,w->before[i],
            w->source.actor_plus_one-1u,w->source.species);
    w->source=(AvpMpScoreCredit){0};
}
/* The destruction mode releases the barrel and consumes its score credit.
 * Retain the exact allocation's owner until its native child-spawn callback. */
static inline void avp_mp_barrel_credit_preserve(AvpMpScoreCredit *source,
    const AvpMpScoreCredit *kill,u32 generation)
{
    if(avp_mp_score_credit_matches(kill,generation))*source=*kill;
}
static inline int avp_mp_score_credit_take(AvpMpScoreCredit *c,u32 generation,
    AvpMpActorNativeState *const actors[AVP_LOCAL_MP_MAX_ACTORS],
    AvpMpActorNativeState **out)
{
    *out=NULL;
    if(!generation || c->generation!=generation || !c->actor_plus_one ||
       c->actor_plus_one>AVP_LOCAL_MP_MAX_ACTORS)return 0;
    AvpMpActorNativeState *a=actors[c->actor_plus_one-1u];
    if(a && a->player.player_type==c->species)*out=a;
    *c=(AvpMpScoreCredit){0};
    return 1;
}
#endif
