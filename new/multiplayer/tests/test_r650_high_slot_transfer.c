/* Exercise the actual host passenger selection, real transition queue, fade
 * state and session membership transactions. Synthetic chamber geometry and
 * join callbacks deliberately isolate host bookkeeping from ROM loading. */
#include "../local_mp_walktest.c"
#include <assert.h>

static AvpMpNativeWorld worlds[2];
static AvpMpRetailMap maps[2];
static uint8_t cells[2][8+64*64*8];
static unsigned joins;
static unsigned refuse_slot=AVP_LOCAL_MP_MAX_ACTORS;
static int create_world(void *u,unsigned campaign,unsigned level,void **out)
{
    (void)u;(void)campaign;
    assert(level==5u||level==6u);
    *out=&worlds[level-5u];return 1;
}
static void destroy_world(void *u,void *w){(void)u;(void)w;}
static int enter_world(void *u,void *w,unsigned p,void *a)
{
    AvpMpWalkHost *t=u; AvpMpActorNativeState *actor=a;
    assert(w && actor && t->entering[p].valid);
    if(p==refuse_slot)return 0;
    actor->player.x_pos=(u32)t->entering[p].new_x;
    actor->player.y_pos=(u32)t->entering[p].new_y;
    joins++;return 1;
}
static void exit_world(void *u,void *w,unsigned p,void *a)
{(void)u;(void)w;(void)p;(void)a;}
static int enter_group(void *u,void *w,AvpMpActorMask mask,void *const a[AVP_LOCAL_MP_MAX_ACTORS])
{
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++)if(mask&AVP_MP_ACTOR_BIT(p))
        assert(enter_world(u,w,p,a[p]));
    return 1;
}
static void reset(AvpMpWalkHost *t,AvpMpActorNativeState *a)
{
    memset(t,0,sizeof *t);memset(a,0,AVP_LOCAL_MP_MAX_ACTORS*sizeof *a);
    avp_local_mp_defaults(&t->session.setup);
    t->actors=AVP_LOCAL_MP_MAX_ACTORS;t->players=4;
    t->session.setup.players=4;t->session.setup.bot_count=64;t->session.running=1;
    t->session.user=t;t->session.backend.create_world=create_world;
    t->session.backend.destroy_world=destroy_world;t->session.backend.enter_world=enter_world;
    t->session.backend.exit_world=exit_world;t->session.backend.enter_world_group=enter_group;
    t->session.worlds[0]=(AvpMpActiveWorld){0,5,AVP_MP_ACTOR_VALID_MASK,&worlds[0],0};
    for(unsigned p=0;p<t->actors;p++){
        t->session.player[p]=a+p;t->session.setup.level[p]=5;
        t->session.setup.bot_enabled[p]=p>=4u;
        a[p].player.player_energy=100;
        a[p].player.x_pos=0x48000;a[p].player.y_pos=0x48000;
    }
    joins=0;refuse_slot=AVP_LOCAL_MP_MAX_ACTORS;
}
static AvpMpActorMask request_mask(AvpMpWalkHost *t,unsigned p,unsigned level,unsigned kind)
{
    AvpMpTransitionRequest r;
    assert(avp_mp_transition_queue(&t->transitions,p,(int16_t)level,0x88000,0x98000,0));
    assert(avp_mp_transition_peek(&t->transitions,p,&r));
    t->exit_kind[p]=kind;t->entering[p]=r;
    /* Same type as production dispatch: no narrowing at either boundary. */
    AvpMpActorMask mask=walk_room_passengers(t,p,&r);
    return mask;
}
static void consume(AvpMpWalkHost *t,AvpMpActorMask mask)
{
    for(unsigned p=0;p<t->actors;p++)if(mask&AVP_MP_ACTOR_BIT(p)){
        AvpMpTransitionRequest r;
        (void)avp_mp_transition_commit(&t->transitions,p,&r);
        assert(!avp_mp_transition_peek(&t->transitions,p,&r));
        memset(&t->entering[p],0,sizeof t->entering[p]);
    }
}
/* Observe the real host UNLP event without starting a DSP voice. */
static AvpRuntimeOps fixture_runtime;
const AvpRuntimeOps *avp_runtime_ops(void){return &fixture_runtime;}
void avp_runtime_bind(const AvpRuntimeOps *ops){fixture_runtime=ops?*ops:(AvpRuntimeOps){0};}
void StopLoop(u32 handle){(void)handle;assert(!"unexpected fallback sound stop");}
static unsigned exit_sound_events;
static u32 exit_sound_last;
static void observe_exit_sound(void *u,unsigned event,u32 a,u32 b,u32 c)
{
    (void)u;(void)b;(void)c;
    if(event==0x554e4c50u){exit_sound_events++;exit_sound_last=a;}
}
static void check_exit_sound(AvpMpWalkHost *t,AvpMpActorNativeState *a)
{
    AvpRuntimeOps saved=*avp_runtime_ops(),ops={0};
    ops.file_event=observe_exit_sound;avp_runtime_bind(&ops);
    unsigned cases=0;
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++)for(unsigned k=0;k<2;k++){
        unsigned kind=k?AVP_DOORS_EXIT_AIRLOCK:AVP_DOORS_EXIT_LIFT;
        unsigned q=(p+1u)%AVP_LOCAL_MP_MAX_ACTORS;
        AvpMpTransitionRequest r;
        reset(t,a);
        worlds[0].doors.level_effect_id=1234u;
        worlds[1].doors.level_effect_id=5678u;
        t->persistent_ready[4]=1;
        t->persistent_world[4].doors.level_effect_id=1234u;
        t->persistent_ready[5]=1;
        t->persistent_world[5].doors.level_effect_id=5678u;
        exit_sound_events=0;exit_sound_last=0;
        walk_release_chamber_effect(t,5,1234u,AVP_DOORS_EXIT_NONE,0);
        walk_release_chamber_effect(t,5,1234u,kind,1);
        assert(exit_sound_events==0 && worlds[0].doors.level_effect_id==1234u);
        assert(avp_mp_transition_queue(&t->transitions,p,4,0x88000,0x98000,0));
        assert(avp_mp_transition_queue(&t->transitions,q,4,0x88000,0x98000,0));
        t->exit_kind[p]=t->exit_kind[q]=kind;
        avp_mp_life_begin(&t->player_life[p]);
        assert(!walk_pending_transition(t,p,&r));
        assert(exit_sound_events==0 && worlds[0].doors.level_effect_id==1234u);
        avp_mp_life_begin(&t->player_life[q]);
        assert(!walk_pending_transition(t,q,&r));
        assert(exit_sound_events==1 && exit_sound_last==1234u);
        assert(worlds[0].doors.level_effect_id==0 && t->persistent_world[4].doors.level_effect_id==0);
        assert(worlds[1].doors.level_effect_id==5678u && t->persistent_world[5].doors.level_effect_id==5678u);
        assert(!walk_pending_transition(t,q,&r) && exit_sound_events==1);
        worlds[0].doors.level_effect_id=4321u;
        assert(avp_mp_transition_queue(&t->transitions,p,4,0x88000,0x98000,0));
        assert(avp_mp_transition_queue(&t->transitions,q,4,0x88000,0x98000,0));
        t->exit_kind[p]=t->exit_kind[q]=kind;
        assert(avp_mp_transition_commit(&t->transitions,p,&r));
        walk_release_chamber_effect(t,5,4321u,kind,0);
        assert(exit_sound_events==1 && worlds[0].doors.level_effect_id==4321u);
        assert(avp_mp_transition_commit(&t->transitions,q,&r));
        walk_release_chamber_effect(t,5,4321u,kind,0);
        assert(exit_sound_events==2 && exit_sound_last==4321u && !worlds[0].doors.level_effect_id);
        worlds[0].doors.level_effect_id=(u32)-1;
        walk_release_chamber_effect(t,5,(u32)-1,kind,0);
        assert(exit_sound_events==2 && !worlds[0].doors.level_effect_id);
        cases++;
    }
    worlds[0].doors.level_effect_id=worlds[1].doors.level_effect_id=0;
    avp_runtime_bind(&saved);
    printf("PASS: %u chamber sound lifecycle cases, unrelated duct/cocoon preserved, last cancellation/completion releases one cue\n",cases);
}
/* Inject transient refusal at the actual host display dispatcher. */
static unsigned respawn_attempts[AVP_LOCAL_MP_MAX_ACTORS];
static int fake_respawn(AvpMpWalkHost *t,unsigned p)
{
    AvpMpActorNativeState *a=t->session.player[p];
    assert(t->player_life[p].phase==AVP_MP_LIFE_WAIT_LEVEL);
    assert(t->player_life[p].fade==128u);
    assert(!walk_amp_world_present(t,p));
    ++respawn_attempts[p];
    t->session.setup.species[p]=AVP_MP_PREDATOR;
    if(respawn_attempts[p]<=2u)return 0;
    a->player.player_energy=100;
    avp_mp_death_camera_end(&t->death_camera[p]);
    return 1;
}
static unsigned species_rolls;
static u16 roll_respawn_species(void){return (u16)species_rolls++;}
static int fake_random_respawn(AvpMpWalkHost *t,unsigned p)
{
    unsigned next=walk_respawn_species_choice(t,p,roll_respawn_species);
    t->session.setup.species[p]=next;
    ++respawn_attempts[p];
    if(respawn_attempts[p]<=2u)return 0;
    ((AvpMpActorNativeState*)t->session.player[p])->player.player_energy=100;
    return 1;
}
static void check_random_species_retry(AvpMpWalkHost *t,AvpMpActorNativeState *a)
{
    reset(t,a);species_rolls=0;
    /* Two successive deaths across all slots, two refusals per death. */
    for(unsigned cycle=0;cycle<2;cycle++){
        memset(respawn_attempts,0,sizeof respawn_attempts);
        unsigned before=species_rolls;
        unsigned old[AVP_LOCAL_MP_MAX_ACTORS];
        for(unsigned p=0;p<t->actors;p++){
            old[p]=t->session.setup.species[p];
            a[p].player.player_energy=0;
            avp_mp_life_begin(&t->player_life[p]);
        }
        for(unsigned f=1;f<=188;f++)for(unsigned p=0;p<t->actors;p++){
            assert(walk_respawn_display_step(t,p,fake_random_respawn));
            unsigned expected=(before+p)%3u;
            assert(t->session.setup.species[p]==(f<124u?old[p]:expected));
            assert(t->respawn_species_choice[p]==(f>=64u && f<124u?expected+1u:0u));
            assert(respawn_attempts[p]==(f<64u?0u:f<94u?1u:f<124u?2u:3u));
        }
        assert(species_rolls==before+AVP_LOCAL_MP_MAX_ACTORS);
    }
    puts("PASS: 136 random-species respawns, 272 refusals, one RNG draw per death, no premature species publication, fresh next-death selection");
}
static int fatal_respawn(AvpMpWalkHost *t,unsigned p)
{(void)t; ++respawn_attempts[p]; return -1;}
static int faulted_respawn(AvpMpWalkHost *t,unsigned p)
{++respawn_attempts[p]; t->session.faulted=1; return 0;}

static void check_respawn_retry(AvpMpWalkHost *t,AvpMpActorNativeState *a)
{
    reset(t,a);
    memset(respawn_attempts,0,sizeof respawn_attempts);
    /* Reproduce the original R654 one-shot display-clock contract. */
    {AvpMpLife old={0}; avp_mp_life_begin(&old);
     for(unsigned f=0;f<63u;f++)assert(!avp_mp_life_display_step(&old));
     assert(avp_mp_life_display_step(&old));avp_mp_life_wait(&old);
     for(unsigned f=0;f<180u;f++)assert(!avp_mp_life_display_step(&old));
     assert(old.phase==AVP_MP_LIFE_WAIT_LEVEL && old.fade==128u);}
    for(unsigned p=0;p<t->actors;p++){
        a[p].player.player_energy=0;
        t->session.setup.species[p]=AVP_MP_MARINE;
        avp_mp_life_begin(&t->player_life[p]);
        avp_mp_death_camera_begin(&t->death_camera[p],1,2,3);
    }
    for(unsigned f=1;f<=188u;f++){
        for(unsigned p=0;p<t->actors;p++){
            assert(walk_respawn_display_step(t,p,fake_respawn));
            assert(respawn_attempts[p]==(f<64u?0u:f<94u?1u:f<124u?2u:3u));
            if(f<124u){
                assert(t->session.setup.species[p]==AVP_MP_MARINE);
                assert(t->death_camera[p].active && a[p].player.player_energy==0);
            }else{
                assert(t->session.setup.species[p]==AVP_MP_PREDATOR);
                assert(!t->death_camera[p].active && a[p].player.player_energy==100);
            }
            assert(!!walk_amp_world_present(t,p)==(f==188u));
            assert(t->player_life[p].fade==(f<64u?2u*f:f<124u?128u:128u-2u*(f-124u)));
        }
    }
    for(unsigned p=0;p<t->actors;p++){
        assert(t->respawn_retry_vbl[p]==0u);
        avp_mp_life_wait(&t->player_life[p]);
        assert(!walk_respawn_display_step(t,p,fatal_respawn));
        assert(respawn_attempts[p]==4u);
        assert(!walk_amp_world_present(t,p));
        t->session.faulted=0;
        assert(!walk_respawn_display_step(t,p,faulted_respawn));
        assert(respawn_attempts[p]==5u && t->session.faulted);
        t->session.faulted=0;
    }
    puts("PASS: 68 simultaneous respawns, 136 transient refusals, 12784 display fields, 136 fatal/faulted cases; original one-shot clock stays black");
}

int main(void)
{
    AvpMpWalkHost *t=calloc(1,sizeof *t);
    AvpMpActorNativeState *a=calloc(AVP_LOCAL_MP_MAX_ACTORS,sizeof *a);
    assert(t&&a);
    for(unsigned k=0;k<2;k++){
        maps[k]=(AvpMpRetailMap){cells[k],sizeof cells[k],64,64,5+k,0};
        worlds[k].map=&maps[k];
        for(unsigned i=0;i<64*64;i++)memset(cells[k]+8+8*i,1,4);
    }
    check_exit_sound(t,a);
    /* Every actor, both directions, independent queue + original fade. */
    reset(t,a);
    for(unsigned p=0;p<t->actors;p++)for(unsigned dest=6;dest>=5;dest--){
        unsigned from=avp_mp_session_player_world(&t->session,p)->level;
        AvpMpActorMask mask=request_mask(t,p,dest,AVP_DOORS_EXIT_NONE);
        if(mask!=AVP_MP_ACTOR_BIT(p)){
            fprintf(stderr,"FAIL solo transfer actor slot %u: passenger mask lost\n",p);return 1;
        }
        assert(walk_is_duct_transfer(t,from,&t->entering[p]));
        avp_mp_life_begin(&t->vent_fade[p]);
        for(unsigned i=0;i<63;i++)assert(!avp_mp_life_display_step(&t->vent_fade[p]));
        assert(avp_mp_life_display_step(&t->vent_fade[p]));
        assert(avp_mp_session_move(&t->session,p,dest));
        assert(avp_mp_session_player_world(&t->session,p)->level==dest);
        assert(avp_mp_session_player_world(&t->session,p)->member_mask&mask);
        assert(a[p].player.x_pos==0x88000&&a[p].player.y_pos==0x98000);
        consume(t,mask);avp_mp_life_resumed(&t->vent_fade[p]);
        for(unsigned i=0;i<64;i++)avp_mp_life_display_step(&t->vent_fade[p]);
        assert(!avp_mp_life_busy(&t->vent_fade[p]));
        for(unsigned q=0;q<t->actors;q++)if(q!=p)
            assert(avp_mp_session_player_world(&t->session,q)->level==5);
    }
    assert(joins==136);
    /* All slots queue on the same tick and share one destination. */
    for(unsigned round=0;round<2;round++){
        reset(t,a);
        for(unsigned p=0;p<t->actors;p++){
            assert(request_mask(t,p,6,AVP_DOORS_EXIT_NONE)==AVP_MP_ACTOR_BIT(p));
            avp_mp_life_begin(&t->vent_fade[p]);
        }
        for(unsigned tick=0;tick<64;tick++)for(unsigned p=0;p<t->actors;p++)
            avp_mp_life_display_step(&t->vent_fade[p]);
        refuse_slot=round?67u:0u;
        for(unsigned p=0;p<t->actors;p++){
            AvpMpTransitionRequest r;
            assert(walk_pending_transition(t,p,&r));
            assert(t->vent_fade[p].phase==AVP_MP_LIFE_WAIT_LEVEL);
            assert(avp_mp_session_move(&t->session,p,6)==(p!=refuse_slot));
            assert(avp_mp_session_player_world(&t->session,p)->level==(p==refuse_slot?5u:6u));
            consume(t,AVP_MP_ACTOR_BIT(p));
            avp_mp_life_resumed(&t->vent_fade[p]);
        }
        assert(joins==67);
        for(unsigned tick=0;tick<64;tick++)for(unsigned p=0;p<t->actors;p++)
            avp_mp_life_display_step(&t->vent_fade[p]);
        unsigned p=refuse_slot;refuse_slot=AVP_LOCAL_MP_MAX_ACTORS;
        assert(request_mask(t,p,6,AVP_DOORS_EXIT_NONE)==AVP_MP_ACTOR_BIT(p));
        avp_mp_life_begin(&t->vent_fade[p]);
        for(unsigned tick=0;tick<64;tick++)avp_mp_life_display_step(&t->vent_fade[p]);
        assert(avp_mp_session_move(&t->session,p,6));
        consume(t,AVP_MP_ACTOR_BIT(p));avp_mp_life_resumed(&t->vent_fade[p]);
        assert(joins==68 && avp_mp_session_world_count(&t->session)==1);
        assert(avp_mp_session_player_world(&t->session,p)->member_mask==AVP_MP_ACTOR_VALID_MASK);
    }
    /* Opposing-direction traffic: every actor queues at once, with even
     * slots travelling 5 -> 6 and odd slots travelling 6 -> 5. Both worlds
     * stay live throughout dispatch, and retain separate overlap grace. */
    reset(t,a);
    AvpMpActorMask expected[2]={0,0};
    for(unsigned p=1;p<t->actors;p+=2){
        assert(request_mask(t,p,6,AVP_DOORS_EXIT_NONE)==AVP_MP_ACTOR_BIT(p));
        assert(avp_mp_session_move(&t->session,p,6));
        consume(t,AVP_MP_ACTOR_BIT(p));
    }
    joins=0;
    for(unsigned p=0;p<t->actors;p++){
        unsigned dest=(p&1u)?5u:6u;
        expected[dest-5u]|=AVP_MP_ACTOR_BIT(p);
        assert(request_mask(t,p,dest,AVP_DOORS_EXIT_NONE)==AVP_MP_ACTOR_BIT(p));
        avp_mp_life_begin(&t->vent_fade[p]);
    }
    for(unsigned tick=0;tick<64;tick++)for(unsigned p=0;p<t->actors;p++)
        avp_mp_life_display_step(&t->vent_fade[p]);
    for(unsigned p=0;p<t->actors;p++){
        AvpMpTransitionRequest r;
        assert(walk_pending_transition(t,p,&r));
        assert(avp_mp_session_move(&t->session,p,(unsigned)r.target_level));
        consume(t,AVP_MP_ACTOR_BIT(p));
        walk_shared_arrival_refresh(t,AVP_MP_ACTOR_BIT(p));
        avp_mp_life_resumed(&t->vent_fade[p]);
        assert(avp_mp_session_world_count(&t->session)==2u);
    }
    assert(joins==t->actors);
    for(unsigned tick=0;tick<64;tick++)for(unsigned p=0;p<t->actors;p++)
        avp_mp_life_display_step(&t->vent_fade[p]);
    for(unsigned p=0;p<t->actors;p++){
        unsigned dest=(p&1u)?5u:6u;
        const AvpMpActiveWorld *w=avp_mp_session_player_world(&t->session,p);
        assert(w && w->level==dest && w->member_mask==expected[dest-5u]);
        assert(walk_amp_world_present(t,p));
        for(unsigned q=0;q<t->actors;q++)if(p!=q)
            assert(!!avp_mp_peer_grace_exempt(&t->peer_spawn_grace,p,q)==((p&1u)==(q&1u)));
    }
    puts("PASS: 68 opposing-direction vent transfers, two live worlds, correct membership and isolated arrival grace");
    /* Shared vent entries must stay permeable only until actual separation.
     * Use the bound (not yet captured) moving pose, then evaluate a later
     * actor's original peer guard without an end-of-tick refresh. */
    reset(t,a);
    unsigned grace_cases=0;
    for(unsigned p=0;p<t->actors;p++)for(unsigned q=0;q<t->actors;q++)if(p!=q){
        unsigned r=(q+1u)%t->actors;if(r==p)r=(r+1u)%t->actors;
        AvpMpActorMask arrivals=AVP_MP_ACTOR_BIT(p)|AVP_MP_ACTOR_BIT(q)|AVP_MP_ACTOR_BIT(r);
        memset(&t->peer_spawn_grace,0,sizeof t->peer_spawn_grace);
        walk_shared_arrival_refresh(t,arrivals);
        assert(avp_mp_peer_grace_exempt(&t->peer_spawn_grace,p,q));
        u32 x=a[p].player.x_pos,y=a[p].player.y_pos;
        walk_peer_arrival_movement(t,p,x+AVP_MP_PEER_CLEARANCE-1u,y);
        assert(avp_mp_peer_grace_exempt(&t->peer_spawn_grace,p,q));
        walk_peer_arrival_movement(t,p,x+AVP_MP_PEER_CLEARANCE,y);
        assert(!avp_mp_peer_grace_exempt(&t->peer_spawn_grace,p,q));
        assert(!avp_mp_peer_grace_exempt(&t->peer_spawn_grace,q,p));
        assert(avp_mp_peer_grace_exempt(&t->peer_spawn_grace,q,r));
        assert(!t->peer_spawn_grace.ignore[p]);
        /* The next actor sees the newly solid peer, not stale grace. */
        AvpMpPeerCollisionView view={0};
        view.count=t->actors;view.from_x=(s32)x;view.from_y=(s32)y;
        view.active[p]=!avp_mp_peer_grace_exempt(&t->peer_spawn_grace,q,p);
        view.x[p]=x+AVP_MP_PEER_CLEARANCE;view.y[p]=y;
        assert(!avp_mp_move_guard_peers(&view,(s32)x+1,(s32)y));
        /* Returning to the old position cannot itself rearm grace. */
        walk_peer_arrival_movement(t,p,x,y);
        assert(!avp_mp_peer_grace_exempt(&t->peer_spawn_grace,p,q));
        grace_cases++;
    }
    printf("PASS: %u ordered actor pairs expire arrival grace immediately, preserve unrelated grace and block same-tick re-entry\n",grace_cases);
    /* A cancelled queue must not leave an actor in WAIT_LEVEL forever. */
    reset(t,a);
    unsigned recovery_cases=0;
    for(unsigned p=0;p<t->actors;p++){
        AvpMpTransitionRequest r;
        for(unsigned ticks=0;ticks<=64;ticks+=16){
            avp_mp_life_begin(&t->vent_fade[p]);
            for(unsigned i=0;i<ticks;i++)avp_mp_life_display_step(&t->vent_fade[p]);
            unsigned brightness=t->vent_fade[p].fade;
            assert(!walk_pending_transition(t,p,&r));
            assert(t->vent_fade[p].fade==brightness);
            for(unsigned i=0;i<64;i++)avp_mp_life_display_step(&t->vent_fade[p]);
            if(avp_mp_life_busy(&t->vent_fade[p])){
                fprintf(stderr,"FAIL orphaned fade actor %u after %u display ticks\n",p,ticks);return 1;
            }
            recovery_cases++;
        }
        assert(request_mask(t,p,6,AVP_DOORS_EXIT_NONE)==AVP_MP_ACTOR_BIT(p));
        avp_mp_life_begin(&t->vent_fade[p]);
        avp_mp_life_begin(&t->player_life[p]);
        assert(!walk_pending_transition(t,p,&r));
        assert(!avp_mp_transition_peek(&t->transitions,p,&r));
        assert(!t->entering[p].valid && !t->entering_reset[p]);
        assert(!avp_mp_life_busy(&t->vent_fade[p]));
        assert(avp_mp_life_busy(&t->player_life[p]));
        assert(avp_mp_session_player_world(&t->session,p)->level==5);
        recovery_cases++;
    }
    printf("PASS: two simultaneous 68-slot arrivals with refused/retried joins; %u orphan/death fade recovery cases\n",recovery_cases);
    /* Walking exits may coexist with a death observed on the same tick,
     * even when there is no duct fade. Never dispatch them into a new life. */
    reset(t,a);
    unsigned cancelled_exits=0, preserved_cocoons=0;
    for(unsigned p=0;p<t->actors;p++)for(unsigned phase=1;phase<=3;phase++){
        AvpMpTransitionRequest r;
        t->player_life[p].phase=(AvpMpLifePhase)phase;
        t->player_life[p].fade=64u;
        for(unsigned k=0;k<2;k++){
            unsigned kind=k?AVP_DOORS_EXIT_AIRLOCK:AVP_DOORS_EXIT_LIFT;
            assert(avp_mp_transition_queue(&t->transitions,p,6,0x88000,0x98000,0));
            assert(avp_mp_transition_peek(&t->transitions,p,&t->entering[p]));
            t->exit_kind[p]=kind;
            if(walk_pending_transition(t,p,&r)){
                fprintf(stderr,"FAIL stale walking exit actor %u life phase %u kind %u\n",p,phase,kind);return 1;
            }
            assert(!avp_mp_transition_peek(&t->transitions,p,&r));
            assert(!t->entering[p].valid && !t->entering_reset[p]);
            assert(t->exit_kind[p]==AVP_DOORS_EXIT_NONE);
            assert(t->player_life[p].phase==(AvpMpLifePhase)phase);
            assert(t->player_life[p].fade==64u);
            assert(avp_mp_session_player_world(&t->session,p)->level==5u);
            cancelled_exits++;
        }
        assert(avp_mp_transition_queue(&t->transitions,p,6,0x88000,0x98000,1));
        assert(walk_pending_transition(t,p,&r) && r.use_cocoon);
        assert(avp_mp_transition_commit(&t->transitions,p,&r));
        preserved_cocoons++;
        memset(&t->player_life[p],0,sizeof t->player_life[p]);
    }
    printf("PASS: %u stale walking exits cancelled, %u cocoon requests preserved\n",cancelled_exits,preserved_cocoons);
    /* An actor absent during a duct fade cannot reserve an airlock seat.
     * The same human can claim the seat immediately after fade-in. */
    reset(t,a);
    AvpMpAirlockRoom room={0};room.exit_x=10;room.exit_y=11;room.exit_side=1;
    room.seat_count=2;room.seats[0].x=10;room.seats[0].y=11;
    room.seats[1].x=11;room.seats[1].y=11;
    const unsigned bot=67;
    t->bots[bot].airlock_level=5;
    t->bots[bot].airlock_panel_offset=(room.exit_y*64u+room.exit_x)*8u+room.exit_side;
    const AvpMpActiveWorld *here=avp_mp_session_player_world(&t->session,bot);
    unsigned seats=0;
    for(unsigned h=0;h<t->players;h++){
        a[h].player.x_pos=0xa8000;a[h].player.y_pos=0xb8000;
        for(unsigned phase=0;phase<4;phase++){
            t->vent_fade[h].phase=(AvpMpLifePhase)phase;
            t->vent_fade[h].fade=phase?64u:0u;
            unsigned expected=phase?0u:1u;
            unsigned actual=walk_bot_airlock_seat(t,bot,here,&worlds[0],&room);
            if(actual!=expected){fprintf(stderr,"FAIL ghost airlock seat human %u phase %u\n",h,phase);return 1;}
            seats++;
        }
        memset(&t->vent_fade[h],0,sizeof t->vent_fade[h]);
        a[h].player.x_pos=a[h].player.y_pos=0x48000;
    }
    printf("PASS: %u human seat lifecycle cases\n",seats);
    /* A low/high leader must retain EVERY passenger in the same enclosed
     * chamber; an outside actor must not be transferred. */
    const unsigned slots[]={0,31,32,63,64,67};
    for(unsigned k=0;k<2;k++){
        reset(t,a);AvpMpActorMask expected=0;
        for(unsigned i=0;i<sizeof slots/sizeof slots[0];i++){
            unsigned p=slots[i];expected|=AVP_MP_ACTOR_BIT(p);
            a[p].player.x_pos=0xa8000;a[p].player.y_pos=0xb8000;
        }
        unsigned leader=k?67:0;
        unsigned kind=k?AVP_DOORS_EXIT_AIRLOCK:AVP_DOORS_EXIT_LIFT;
        /* Independent matching request from a high-slot passenger. */
        unsigned other=k?32:67;
        assert(avp_mp_transition_queue(&t->transitions,other,6,0x88000,0x98000,0));
        t->exit_kind[other]=kind;
        AvpMpActorMask mask=request_mask(t,leader,6,kind);
        assert(mask==expected);
        assert(avp_mp_session_move_group(&t->session,mask,6));
        assert(joins==6);
        consume(t,mask);
        for(unsigned p=0;p<t->actors;p++){
            unsigned in=(mask&AVP_MP_ACTOR_BIT(p))!=0;
            assert(avp_mp_session_player_world(&t->session,p)->level==(in?6u:5u));
            if(in)assert(a[p].player.x_pos==0x88000&&a[p].player.y_pos==0x98000);
        }
    }
    /* A vent passenger fading in has no pending request, but is still
     * absent from the world. Check each actor at both mask boundaries, all
     * fade phases, and both kinds of chamber. An alive actor can join. */
    unsigned fade_cases=0;
    for(unsigned k=0;k<2;k++)for(unsigned i=0;i<sizeof slots/sizeof slots[0];i++){
        unsigned passenger=slots[i],leader=passenger?0:67;
        for(unsigned phase=0;phase<4;phase++){
            reset(t,a);
            a[leader].player.x_pos=a[passenger].player.x_pos=0xa8000;
            a[leader].player.y_pos=a[passenger].player.y_pos=0xb8000;
            t->vent_fade[passenger].phase=(AvpMpLifePhase)phase;
            t->vent_fade[passenger].fade=phase?64:0;
            unsigned kind=k?AVP_DOORS_EXIT_AIRLOCK:AVP_DOORS_EXIT_LIFT;
            AvpMpActorMask expected=AVP_MP_ACTOR_BIT(leader);
            if(phase==AVP_MP_LIFE_ALIVE)expected|=AVP_MP_ACTOR_BIT(passenger);
            AvpMpActorMask actual=request_mask(t,leader,6,kind);
            if(actual!=expected){
                fprintf(stderr,"FAIL chamber includes fading actor %u phase %u kind %u\n",passenger,phase,kind);
                return 1;
            }
            assert(t->entering[passenger].valid==(phase==AVP_MP_LIFE_ALIVE));
            fade_cases++;
        }
    }
    /* A per-player claim may use any of the 68 bits. Respawning a player
     * must clear that bit only, including the upper 64-bit word. */
    reset(t,a);
    AvpAmp item={0};item.xpos=0x48000;item.ypos=0x48000;item.astype=COLL_S1;
    t->collected_identity[0][0]=walk_pickup_identity(&item);
    t->collected_items[0][0]=AVP_MP_ACTOR_VALID_MASK;
    assert(avp_mp_corpse_add(&t->corpses,1,0,0x48000,0x48000,0,10));
    for(unsigned p=0;p<t->actors;p++){
        assert(!walk_mp_item_available(t,p,1,0,&item));
        walk_reset_mp_item_claims(t,p);
        assert(walk_mp_item_available(t,p,1,0,&item));
        for(unsigned q=0;q<t->actors;q++)if(q!=p)
            assert(!walk_mp_item_available(t,q,1,0,&item));
        t->collected_items[0][0]|=AVP_MP_ACTOR_BIT(p);
        assert(avp_mp_corpse_claim_at(&t->corpses,1,p,0x48000,0x48000));
        assert(!avp_mp_corpse_claim_at(&t->corpses,1,p,0x48000,0x48000));
    }
    assert(t->corpses.records[0].looted_mask==AVP_MP_ACTOR_VALID_MASK);
    walk_reset_mp_item_claims(t,128u); /* guard before constructing a bit */
    assert(t->collected_items[0][0]==AVP_MP_ACTOR_VALID_MASK);
    reset(t,a);
    unsigned protection_cases=0;
    for(unsigned p=0;p<t->actors;p++){
        AvpMpLife *life=&t->player_life[p];
        avp_mp_life_begin(life);
        if(walk_amp_world_present(t,p)){fprintf(stderr,"FAIL death protection actor %u\n",p);return 1;}
        avp_mp_life_wait(life);
        assert(!walk_amp_world_present(t,p));
        avp_mp_life_resumed(life);
        for(unsigned f=0;f<64u;f++){
            assert(!walk_amp_world_present(t,p));
            assert(a[p].player.player_energy==100);
            assert(walk_amp_world_present(t,(p+1u)%t->actors));
            avp_mp_life_display_step(life);protection_cases++;
        }
        assert(walk_amp_world_present(t,p));
    }
    {uint32_t pixels[2]={0xff123456u,0xff654321u};
     AvpLocalMpSourceFrame frame={pixels,1u,1u,2u,0};
     avp_mp_life_begin(&t->vent_fade[67]);
     avp_mp_life_begin(&t->vent_fade[32]);
     for(unsigned v=0;v<t->players;v++){
        pixels[0]=0xff123456u+v;
        assert(walk_preserve_vent_view(t,v,67,&frame));
     }
     for(unsigned v=0;v<t->players;v++){
        pixels[0]=0xff999999u;
        assert(walk_preserve_vent_view(t,v,67,&frame));
        assert(pixels[0]==0xff123456u+v && pixels[1]==0xff654321u);
     }
     pixels[0]=0xffabcdefu;
     assert(walk_preserve_vent_view(t,0,32,&frame));
     assert(pixels[0]==0xffabcdefu);
     pixels[0]=0;
     assert(walk_preserve_vent_view(t,0,32,&frame));
     assert(pixels[0]==0xffabcdefu);
     pixels[0]=0xff234567u;
     assert(walk_preserve_vent_view(t,0,0,&frame));
     assert(pixels[0]==0xff234567u && !t->vent_frame[0].pixels);
     avp_mp_life_wait(&t->vent_fade[67]);
     avp_mp_life_resumed(&t->vent_fade[67]);
     for(unsigned v=1;v<t->players;v++){
        pixels[0]=0xffabcdefu+v;
        assert(walk_preserve_vent_view(t,v,67,&frame));
        assert(pixels[0]==0xffabcdefu+v && !t->vent_frame[v].pixels);
     }
    }
    printf("PASS: %u protected respawn display fields across all slots; four independent Spycam vent snapshots, subject switches and destination release\n",protection_cases);
    check_respawn_retry(t,a);
    check_random_species_retry(t,a);
    free(a);free(t);printf("PASS: 136 solo duct transfers, two six-actor chamber transfers, %u fade/chamber cases, 68 pickup reset and corpse claim slots\n",fade_cases);return 0;
}
