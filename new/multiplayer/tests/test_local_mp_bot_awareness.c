#include "local_mp_bot_awareness.h"
#include "local_mp_bot_targeting.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
static int mock_los(void *ctx,uint32_t from_x,uint32_t from_y,
                    uint32_t to_x,uint32_t to_y)
{
    const uint32_t *max_x=(const uint32_t *)ctx;
    (void)from_x;(void)from_y;(void)to_y;
    return to_x<=*max_x;
}
int main(void)
{
    /* Keep the acquired opponent across alternating nearest candidates,
     * short occlusion, and high actor indices; abandon invalid generations. */
    for(unsigned slot=0;slot<68u;slot++){
        AvpMpBotContact targets[68]={0};AvpMpBotCombatLock lock={0};
        targets[slot]=(AvpMpBotContact){.level=2,.serial=7,.known=1,.sight=1};
        avp_mp_bot_lock_acquire(&lock,&targets[slot],slot,2,10);
        for(unsigned tick=11;tick<=40;tick++){
            unsigned other=(slot+1u)%68u;
            targets[other]=(AvpMpBotContact){.level=2,.serial=8,.known=1,.sight=1,.x=tick%2u};
            assert(avp_mp_bot_lock_keep(&lock,targets,68,2,tick) && lock.slot==slot);
        }
        targets[slot].sight=0;
        for(unsigned tick=41;tick<=46;tick++)assert(avp_mp_bot_lock_keep(&lock,targets,68,2,tick));
        assert(!avp_mp_bot_lock_keep(&lock,targets,68,2,47));
        targets[slot].sight=1;avp_mp_bot_lock_acquire(&lock,&targets[slot],slot,2,48);
        targets[slot].serial++;assert(!avp_mp_bot_lock_keep(&lock,targets,68,2,49));
        avp_mp_bot_lock_acquire(&lock,&targets[slot],slot,2,50);
        assert(!avp_mp_bot_lock_keep(&lock,targets,68,3,51));
    }
    /* R683: longer melee retention stays within observed contact memory,
     * cannot refresh itself without sight and rejects a recycled actor. */
    for(unsigned slot=0;slot<68u;slot++){
        AvpMpBotContact targets[68]={0};AvpMpBotCombatLock lock={0};
        avp_bot_contact_update(&targets[slot],2,7,100,1,2,1,0);
        avp_mp_bot_lock_acquire(&lock,&targets[slot],slot,2,100);
        for(unsigned tick=101;tick<=140;tick++){
            avp_bot_contact_update(&targets[slot],2,7,tick,900,901,0,0);
            assert(avp_mp_bot_lock_keep_budget(&lock,targets,68,2,tick,AVP_BOT_MEMORY_TICKS));
            assert(targets[slot].x==1 && targets[slot].y==2 && lock.last_sight==100);
        }
        assert(!avp_mp_bot_lock_keep_budget(&lock,targets,68,2,141,AVP_BOT_MEMORY_TICKS));
        avp_bot_contact_update(&targets[slot],2,7,142,1,2,1,0);
        avp_mp_bot_lock_acquire(&lock,&targets[slot],slot,2,142);
        avp_bot_contact_update(&targets[slot],2,8,143,900,901,0,0);
        assert(!avp_mp_bot_lock_keep_budget(&lock,targets,68,2,143,AVP_BOT_MEMORY_TICKS));
    }
    /* R684: bounded door credit, never duplicate ticks or other identities. */
    for(unsigned slot=0;slot<68u;slot++){
        AvpMpBotContact targets[68]={0};AvpMpBotCombatLock lock={0};
        unsigned other=(slot+1u)%68u;
        avp_bot_contact_update(&targets[slot],2,7,100,1,2,1,0);
        avp_mp_bot_lock_acquire(&lock,&targets[slot],slot,2,100);
        for(unsigned tick=101;tick<=164;tick++){
            unsigned before=lock.door_credit;
            avp_mp_bot_lock_door_progress(&lock,1,2,0,slot,tick-1,tick);
            avp_mp_bot_lock_door_progress(&lock,1,3,1,slot,tick-1,tick);
            avp_mp_bot_lock_door_progress(&lock,1,2,1,other,tick-1,tick);
            avp_mp_bot_lock_door_progress(&lock,1,2,1,slot,tick-2,tick);
            assert(lock.door_credit==before);
            avp_mp_bot_lock_door_progress(&lock,1,2,1,slot,tick-1,tick);
            avp_mp_bot_lock_door_progress(&lock,1,2,1,slot,tick-1,tick);
            assert(lock.door_credit==(tick<=124?tick-100:24));
            assert(avp_mp_bot_lock_contact_budget(&lock,1,2,other,40)==40);
            assert(avp_mp_bot_lock_contact_budget(&lock,1,3,slot,40)==40);
            assert(avp_mp_bot_lock_contact_budget(&lock,1,2,slot,120)==120);
            assert(avp_mp_bot_lock_budget(&lock,0)==6);
            avp_bot_contact_update_budget(&targets[slot],2,7,tick,900,901,0,0,
                avp_mp_bot_lock_contact_budget(&lock,1,2,slot,40));
            assert(avp_mp_bot_lock_keep_budget(&lock,targets,68,2,tick,avp_mp_bot_lock_budget(&lock,1)));
            assert(targets[slot].x==1 && targets[slot].y==2 && lock.last_sight==100);
        }
        avp_bot_contact_update_budget(&targets[slot],2,7,165,900,901,0,0,64);
        assert(!avp_mp_bot_lock_keep_budget(&lock,targets,68,2,165,64));
        avp_bot_contact_update(&targets[slot],2,7,166,1,2,1,0);
        avp_mp_bot_lock_acquire(&lock,&targets[slot],slot,2,166);
        assert(lock.door_credit==0);
        avp_mp_bot_lock_door_progress(&lock,1,2,1,slot,166,167);
        assert(lock.door_credit==1);
        assert(avp_mp_bot_lock_keep_budget(&lock,targets,68,2,167,41));
        assert(lock.door_credit==0 && lock.last_sight==167);
        avp_mp_bot_lock_door_progress(&lock,1,2,1,slot,167,168);
        assert(lock.door_credit==1);
        avp_mp_bot_lock_door_progress(&lock,0,2,1,slot,168,169);
        assert(lock.door_credit==0 && avp_mp_bot_lock_budget(&lock,0)==6);
    }
    puts("PASS 68 bounded door-credit identities, nonprogress, cap, reset, ranged exclusion");
    /* Competing hits cannot replace an acquired attacker's bounded cue. */
    for(unsigned slot=0;slot<68u;slot++){
        const unsigned other=(slot+1u)%68u,base=300u;
        AvpMpBotHitCue hit={0};
        AvpMpBotCombatLock lock={.valid=1u,.slot=base+slot,.level=2u,.serial=7u,.last_sight=100u};
        avp_mp_bot_hit_record(&hit,&lock,slot,base,2,7,100);
        for(unsigned tick=101;tick<=112;tick++){
            avp_mp_bot_hit_record(&hit,&lock,other,base,2,8,tick);
            assert(avp_mp_bot_hit_recent(&hit,slot,2,7,tick));
            assert(!avp_mp_bot_hit_recent(&hit,other,2,8,tick));
            assert(!avp_mp_bot_hit_recent(&hit,slot,3,7,tick));
            assert(!avp_mp_bot_hit_recent(&hit,slot,2,8,tick));
        }
        assert(!avp_mp_bot_hit_recent(&hit,slot,2,7,113));
        avp_mp_bot_hit_record(&hit,&lock,other,base,2,8,113);
        assert(avp_mp_bot_hit_recent(&hit,other,2,8,113));
        lock.valid=0;
        avp_mp_bot_hit_record(&hit,&lock,slot,base,2,7,114);
        assert(avp_mp_bot_hit_recent(&hit,slot,2,7,114));
        assert(!avp_mp_bot_hit_recent(&hit,slot,2,7,113));
    }
    /* A close actual attacker overrides a distant lock, including rear
       contacts; stale, occluded, respawned and distant contacts cannot. */
    for(unsigned slot=0;slot<68u;slot++){
        const unsigned base=300u,other=(slot+1u)%68u;
        AvpMpBotContact targets[368]={0};
        AvpMpBotCombatLock lock={.valid=1,.slot=base+other,.level=2,.serial=8};
        AvpMpBotHitCue close={0},normal={0};
        targets[base+slot]=(AvpMpBotContact){.known=1,.sight=1,.level=2,
            .serial=7,.x=9u*65536u,.y=10u*65536u};
        avp_mp_bot_hit_record(&close,&lock,slot,base,2,7,100);
        avp_mp_bot_hit_record(&normal,&lock,other,base,2,8,101);
        assert(avp_mp_bot_close_hit_preempts(&close,&lock,base,68,2,101,
            10u*65536u,10u*65536u,targets));
        assert(!avp_mp_bot_close_hit_preempts(&close,&lock,base,68,2,113,
            10u*65536u,10u*65536u,targets));
        assert(!avp_mp_bot_close_hit_preempts(&close,&lock,base,68,2,101,
            12u*65536u,10u*65536u,targets));
        targets[base+slot].sight=0;
        assert(!avp_mp_bot_close_hit_preempts(&close,&lock,base,68,2,101,
            10u*65536u,10u*65536u,targets));
        targets[base+slot].sight=1;targets[base+slot].serial=8;
        assert(!avp_mp_bot_close_hit_preempts(&close,&lock,base,68,2,101,
            10u*65536u,10u*65536u,targets));
        targets[base+slot].serial=7;
        avp_mp_bot_lock_acquire(&lock,&targets[base+slot],base+slot,2,101);
        avp_mp_bot_hit_record(&close,&lock,other,base,2,8,102);
        assert(close.source_plus_one==slot+1u);
        assert(!avp_mp_bot_close_hit_preempts(&close,&lock,base,68,2,102,
            10u*65536u,10u*65536u,targets));
    }
    puts("PASS close-hit preemption, all 68 identities, bounded visibility and commitment");
    AvpMpBotContact c={0};
    const uint32_t u=65536u;
    /* Original MAZE4 tracker: 3 metres per tile, 15-m limit exclusive.
       The off-axis shape is intentionally not a Euclidean circle. */
    assert(avp_bot_motion_range(10*u,10*u,10*u,14*u));
    assert(!avp_bot_motion_range(10*u,10*u,10*u,15*u));
    assert(avp_bot_motion_range(10*u,10*u,12*u,14*u));
    assert(!avp_bot_motion_range(10*u,10*u,14*u,14*u));
    assert(avp_bot_motion_range(10*u,10*u,10*u,15*u-1u));
    /* Facing +X, target in front visible; behind, side and beyond
       8 original map tiles cannot grant optical awareness. */
    assert(avp_bot_in_view(0u,10*u,10*u,13*u,10*u));
    assert(!avp_bot_in_view(0u,10*u,10*u,9*u,10*u));
    assert(!avp_bot_in_view(0u,10*u,10*u,10*u,13*u));
    assert(!avp_bot_in_view(0u,10*u,10*u,19*u,10*u));
    /* R298: a living Facehugger at 3 tiles BEHIND or to either side is
     * noticed without a Marine tracker. Other nearby melee and ranged
     * opponents use shorter distances; a distant rear enemy stays hidden.
     * Original wall/closed-door LOS still has to pass at call site. */
    assert(avp_bot_in_view_or_nearby(0u,10*u,10*u,7*u,10*u,4u));
    assert(avp_bot_in_view_or_nearby(0u,10*u,10*u,10*u,13*u,4u));
    assert(avp_bot_in_view_or_nearby(0u,10*u,10*u,10*u,7*u,4u));
    assert(avp_bot_in_view_or_nearby(0u,10*u,10*u,7*u,10*u,3u));
    assert(!avp_bot_in_view_or_nearby(0u,10*u,10*u,6*u,10*u,3u));
    assert(!avp_bot_in_view_or_nearby(0u,10*u,10*u,5*u,10*u,4u));
    assert(!avp_bot_in_view_or_nearby(0u,10*u,10*u,7*u,10*u,2u));
    assert(!avp_bot_in_view_or_nearby(0u,10*u,10*u,9*u,10*u,0u));
    assert(avp_bot_in_view_or_nearby(0u,10*u,10*u,14*u,10*u,0u));
    {
        uint32_t wall=12u*u;
        const uint32_t back=7u*u;
        assert(avp_bot_in_view_or_nearby(0u,10*u,10*u,back,10*u,4u));
        assert(!mock_los(&wall,10*u,10*u,back+8u*u,10*u));
        /* Proximity alone is never enough to override the LOS veto. */
        wall=6u*u;
        assert(!mock_los(&wall,10*u,10*u,back,10*u));
    }
    /* No omniscient initial contact. A sighting captures position once;
       unseen target movement is NOT copied into the contact. */
    avp_bot_contact_update(&c,3,8,10,11*u,12*u,0,0);
    assert(!c.known && !c.sight && !c.tracker);
    avp_bot_contact_update(&c,3,8,11,11*u,12*u,1,0);
    assert(c.known && c.sight && c.x==11*u);
    avp_bot_contact_update(&c,3,8,12,15*u,16*u,0,0);
    assert(c.known && !c.sight && c.x==11*u && c.y==12*u);
    avp_bot_contact_update(&c,3,8,51,20*u,20*u,0,0);
    assert(c.known && c.x==11*u); /* exactly 40 ticks of memory */
    avp_bot_contact_update(&c,3,8,52,20*u,20*u,0,0);
    assert(!c.known);
    /* Real Marine scanner can refresh behind-wall intel only in range. */
    avp_bot_contact_update(&c,3,8,53,15*u,16*u,0,1);
    assert(c.known && c.tracker && !c.sight && c.x==15*u);
    avp_bot_contact_update(&c,3,9,54,15*u,16*u,0,0);
    assert(!c.known); /* retail AMP slot reused */
    avp_bot_contact_update(&c,3,9,55,15*u,16*u,1,0);
    avp_bot_contact_update(&c,4,9,56,15*u,16*u,0,0);
    assert(!c.known); /* different retained world */
    {
        AvpMpBotTrail trail={0};
        AvpMpBotTrailPoint b={0};
        uint32_t wall=11u*u;
        AvpMpBotContact breadcrumb={0};
        /* Invisible target drops coordinates only after moving 0.25 tile;
         * world movement is not disclosed unless LOS and view cone pass. */
        avp_bot_trail_sample(&trail,3u,12u,100u,11u*u,10u*u);
        avp_bot_trail_sample(&trail,3u,12u,101u,11u*u+100u,10u*u);
        assert(trail.count==1u);
        avp_bot_trail_sample(&trail,3u,12u,102u,12u*u,10u*u);
        assert(trail.count==2u);
        assert(avp_bot_trail_visible(&trail,3u,12u,103u,0u,10u*u,
            10u*u,mock_los,&wall,&b));
        assert(b.x==11u*u && b.tick==100u); /* newer trail behind wall */
        avp_bot_contact_update(&breadcrumb,3u,12u,103u,19u*u,19u*u,0,0);
        assert(!breadcrumb.known);
        avp_bot_contact_breadcrumb(&breadcrumb,&b,103u);
        assert(breadcrumb.known && breadcrumb.x==11u*u);
        assert(!breadcrumb.sight && !breadcrumb.tracker);
        /* Once the bot reaches a stale contact square, its already-seen
         * mark must not cause another stationary investigation loop. */
        avp_bot_contact_investigated(&breadcrumb);
        assert(!breadcrumb.known);
        avp_bot_contact_breadcrumb(&breadcrumb,&b,104u);
        assert(!breadcrumb.known);
        /* Same breadcrumb must NOT become permanent tracking. */
        avp_bot_contact_update(&breadcrumb,3u,12u,141u,19u*u,19u*u,0,0);
        assert(!breadcrumb.known);
        assert(!avp_bot_trail_visible(&trail,3u,12u,141u,0u,10u*u,
            10u*u,mock_los,&wall,&b));
        wall=20u*u;
        assert(avp_bot_trail_visible(&trail,3u,12u,120u,0u,10u*u,
            10u*u,mock_los,&wall,&b));
        assert(b.x==12u*u); /* newest visible sighted breadcrumb wins */
        assert(!avp_bot_trail_visible(&trail,3u,12u,120u,0x80000000u,
            10u*u,10u*u,mock_los,&wall,&b)); /* facing away */
        assert(!avp_bot_trail_visible(&trail,3u,13u,120u,0u,
            10u*u,10u*u,mock_los,&wall,&b)); /* respawn generation */
        assert(!avp_bot_trail_visible(&trail,4u,12u,120u,0u,
            10u*u,10u*u,mock_los,&wall,&b)); /* different source level */
        avp_bot_trail_sample(&trail,3u,13u,121u,13u*u,10u*u);
        assert(trail.count==1u); /* reused target slot clears old samples */
        avp_bot_trail_clear(&trail);
        assert(trail.count==0u);
    }
    /* R473: even a close scanner blip cannot interrupt supplies. */
    {
        const uint64_t tile_sq=(uint64_t)u*u;
        assert(avp_mp_bot_contact_interrupts_supply(1,25u*tile_sq));
        assert(!avp_mp_bot_contact_interrupts_supply(0,4u*tile_sq));
        assert(!avp_mp_bot_contact_interrupts_supply(0,9u*tile_sq));
        assert(!avp_mp_bot_contact_interrupts_supply(0,16u*tile_sq));
        assert(!avp_mp_bot_contact_interrupts_supply(0,25u*tile_sq));
    }
    /* R8 DM dropped the native AMP target on entry to its player scan.
     * The guard must preserve a visible enemy when players are only known
     * from stale trails, and prefer an actually seen nearer player. */
    assert(!avp_mp_bot_dm_prefer_player(1,1,4,0,1,0));
    assert(!avp_mp_bot_dm_prefer_player(1,1,4,1,5,0));
    assert(avp_mp_bot_dm_prefer_player(1,1,5,1,4,0));
    assert(avp_mp_bot_dm_prefer_player(1,0,1,1,5,0));
    assert(!avp_mp_bot_dm_prefer_player(0,0,0,0,((uint64_t)6u<<16)*((uint64_t)6u<<16),1));
    /* R12 only elevated native AMP enemies inside three tiles. Its
     * scavenge goal therefore overrode perfectly visible enemies at normal
     * ranged-weapon distances. Immediate engagement must work at five
     * tiles and must not give bots supernatural awareness. */
    {
        const uint64_t u2=(uint64_t)u*(uint64_t)u;
        assert(avp_mp_bot_immediate_contact_prefer(0,1,0,25u*u2,0,0,0));
        assert(avp_mp_bot_immediate_contact_prefer(2,1,0,25u*u2,0,0,0));
        assert(avp_mp_bot_immediate_contact_prefer(1,1,0,25u*u2,0,0,0));
        assert(!avp_mp_bot_immediate_contact_prefer(0,0,0,1u*u2,0,0,0));
        assert(!avp_mp_bot_immediate_contact_prefer(0,1,0,36u*u2,0,0,0));
        assert(avp_mp_bot_immediate_contact_prefer(0,0,1,9u*u2,0,0,0));
        assert(avp_mp_bot_immediate_contact_prefer(0,1,0,25u*u2,
                                                  1,0,4u*u2));
        assert(!avp_mp_bot_immediate_contact_prefer(0,0,1,1u*u2,
                                                   1,1,25u*u2));
        assert(!avp_mp_bot_immediate_contact_prefer(0,1,0,25u*u2,
                                                   1,1,9u*u2));
    }
    puts("PASS: 15m original tracker geometry, forward optical FOV, cached last-known position, timeout and generation/level isolation");
    return 0;
}
