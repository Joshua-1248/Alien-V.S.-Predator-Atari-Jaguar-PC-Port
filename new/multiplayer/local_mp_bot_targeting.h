#ifndef AVP_LOCAL_MP_BOT_TARGETING_H
#define AVP_LOCAL_MP_BOT_TARGETING_H
#include <stdint.h>
#include "local_mp_bot_awareness.h"
/* Combat commitment uses contact identity, not nearest-distance jitter. */
typedef struct AvpMpBotCombatLock {
    unsigned valid,slot,level; uint32_t serial; uint64_t last_sight;
    unsigned door_credit; uint64_t door_credit_tick;
} AvpMpBotCombatLock;
/* Count only prior consecutive ticks with actual opening progress, for the
 * same remembered melee target and world. At most 24 ticks (2.4s), no
 * refresh of last_sight or cached coordinates. A stuck/closing door earns
 * nothing. The host calls before contact expiry; repeat calls are idempotent. */
#define AVP_MP_BOT_DOOR_CREDIT_MAX 24u
static inline void avp_mp_bot_lock_door_progress(AvpMpBotCombatLock *l,
    unsigned melee,unsigned level,unsigned progress,unsigned slot,
    uint64_t planner_tick,uint64_t tick)
{
    if(!l->valid)return;
    if(!melee){l->door_credit=0u;l->door_credit_tick=0u;return;}
    if(progress && l->level==level && l->slot==slot && tick>planner_tick &&
       tick-planner_tick==1u && planner_tick>=l->last_sight &&
       tick>l->door_credit_tick && l->door_credit<AVP_MP_BOT_DOOR_CREDIT_MAX){
        l->door_credit++;l->door_credit_tick=tick;
    }
}
static inline unsigned avp_mp_bot_lock_budget(const AvpMpBotCombatLock *l,
    unsigned melee)
{
    return melee?AVP_BOT_MEMORY_TICKS+l->door_credit:6u;
}
static inline unsigned avp_mp_bot_lock_contact_budget(const AvpMpBotCombatLock *l,
    unsigned melee,unsigned level,unsigned slot,unsigned ordinary)
{
    if(melee && l->valid && l->level==level && l->slot==slot){
        const unsigned budget=avp_mp_bot_lock_budget(l,1u);
        if(budget>ordinary)return budget;
    }
    return ordinary;
}
/* Melee fighters can investigate a remembered corner for the existing
 * four-second contact memory. Ranged combat retains its short lock. */
static inline int avp_mp_bot_lock_keep_budget(AvpMpBotCombatLock *l,
    const AvpMpBotContact *contacts,unsigned count,unsigned level,uint64_t tick,
    unsigned sight_budget)
{
    if(!l->valid || l->slot>=count || l->level!=level || tick<l->last_sight){l->valid=0;return 0;}
    const AvpMpBotContact *c=&contacts[l->slot];
    if(!c->known || c->level!=level || c->serial!=l->serial){l->valid=0;return 0;}
    if(c->sight){l->last_sight=tick;l->door_credit=0u;l->door_credit_tick=0u;return 1;}
    if(tick-l->last_sight<=sight_budget)return 1;
    l->valid=0;return 0;
}
static inline int avp_mp_bot_lock_keep(AvpMpBotCombatLock *l,
    const AvpMpBotContact *contacts,unsigned count,unsigned level,uint64_t tick)
{
    return avp_mp_bot_lock_keep_budget(l,contacts,count,level,tick,6u);
}
static inline void avp_mp_bot_lock_acquire(AvpMpBotCombatLock *l,
    const AvpMpBotContact *c,unsigned slot,unsigned level,uint64_t tick)
{
    if(c->known && c->sight && c->level==level)
        *l=(AvpMpBotCombatLock){.valid=1u,.slot=slot,.level=level,.serial=c->serial,.last_sight=tick};
}

/* A rear hit is a bounded directional cue, long enough for a native
 * Marine/Predator to turn through 180 degrees at the damage reaction rate.
 * The host still checks current range, cloak and original LOS every tick.
 * Other shooters must not erase the cue for an already committed attacker. */
#define AVP_MP_BOT_HIT_CUE_TICKS 12u
typedef struct AvpMpBotHitCue {
    unsigned source_plus_one,level; uint32_t serial; uint64_t tick;
} AvpMpBotHitCue;
static inline int avp_mp_bot_hit_recent(const AvpMpBotHitCue *h,
    unsigned actor,unsigned level,uint32_t serial,uint64_t tick)
{
    return h->source_plus_one==actor+1u && h->level==level &&
        h->serial==serial && tick>=h->tick &&
        tick-h->tick<=AVP_MP_BOT_HIT_CUE_TICKS;
}
static inline void avp_mp_bot_hit_record(AvpMpBotHitCue *h,
    const AvpMpBotCombatLock *lock,unsigned actor,unsigned contact_base,
    unsigned level,uint32_t serial,uint64_t tick)
{
    if(lock->valid && lock->level==level && lock->slot>=contact_base &&
       lock->slot!=contact_base+actor &&
       avp_mp_bot_hit_recent(h,lock->slot-contact_base,level,lock->serial,tick))
        return;
    *h=(AvpMpBotHitCue){actor+1u,level,serial,tick};
}

/* Close actual damage has its own cue so distant fire cannot erase it.
 * 1.5 tiles at impact; 2 tiles at selection allows a brief turning response.
 * Preserve a currently engaged close attacker when two attackers alternate. */
#define AVP_MP_BOT_CLOSE_HIT_RADIUS 98304u
#define AVP_MP_BOT_CLOSE_REACT_RADIUS 131072u
static inline int avp_mp_bot_close_hit_preempts(const AvpMpBotHitCue *h,
    const AvpMpBotCombatLock *lock,unsigned base,unsigned count,unsigned level,
    uint64_t tick,uint32_t x,uint32_t y,const AvpMpBotContact *contacts)
{
    if(!h->source_plus_one || h->source_plus_one>count)return 0;
    const unsigned slot=base+h->source_plus_one-1u;
    const AvpMpBotContact *c=&contacts[slot];
    if(!c->known || !c->sight || c->level!=level ||
       !avp_mp_bot_hit_recent(h,h->source_plus_one-1u,level,c->serial,tick))return 0;
    const int64_t dx=(int64_t)c->x-x,dy=(int64_t)c->y-y;
    const uint64_t r=AVP_MP_BOT_CLOSE_REACT_RADIUS;
    return (uint64_t)(dx*dx+dy*dy)<=r*r &&
           (!lock->valid || lock->slot!=slot || lock->serial!=c->serial);
}

/* Live bot target selection: only native sight or an actually-owned Marine
 * motion-tracker contact can interrupt searching/scavenging. A live optical
 * contact wins over a radar-only one even if the radar contact is closer.
 * Bot fire still requires direct optical contact and original weapon reach.
 * Distances are squared original 16.16 Jaguar map coordinates. */
static inline int avp_mp_bot_immediate_contact_prefer(unsigned species,
    unsigned sight,unsigned tracker,uint64_t distance_sq,
    unsigned selected,unsigned selected_sight,uint64_t selected_distance_sq)
{
    /* Marines and Predators can fight at normal ranged gun distance. Alien
     * melee fighters must physically approach; they can start approaching
     * an observed target just as early, without firing through a wall. */
    const uint64_t range=((uint64_t)6u<<16);
    (void)species;
    if(!(sight||tracker)||distance_sq>=range*range)return 0;
    if(!selected)return 1;
    if((!!sight)!=(!!selected_sight))return !!sight;
    return distance_sq<selected_distance_sq;
}
/* An unseen scanner contact is information, not a combat emergency.
 * It must not interrupt an otherwise valid supply or health objective. */
static inline int avp_mp_bot_contact_interrupts_supply(unsigned sight,
    uint64_t distance_sq)
{
    (void)distance_sq;
    return !!sight;
}
/* Deathmatch-only arbitration. This preserves native AMP hostiles as valid
 * opponents: a PvP opponent can replace them only when acquired and the
 * opponent is currently visible over a stale AMP, or is closer at equal
 * visibility. Do not discard original enemies when there are no players. */
static inline int avp_mp_bot_dm_prefer_player(unsigned existing_hostile,
    unsigned existing_visible,uint64_t existing_dist,
    unsigned candidate_visible,uint64_t candidate_dist,
    unsigned has_other_goal)
{
    if(existing_hostile){
        if(existing_visible && !candidate_visible)return 0;
        if((!!existing_visible)==(!!candidate_visible) &&
           candidate_dist>=existing_dist)return 0;
        return 1;
    }
    if(has_other_goal && !candidate_visible &&
       candidate_dist>((uint64_t)5u<<16)*((uint64_t)5u<<16))return 0;
    return 1;
}
#endif
