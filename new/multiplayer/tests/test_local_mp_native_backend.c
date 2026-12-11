/* Genuine native scope -> generic session -> four-frame compositor integration.
 * The callbacks deliberately avoid unbound original renderer/sound/AI; output
 * pixels are TEST ONLY, not a claim of finished multiplayer or original HUD. */
#include "local_mp_native_backend.h"
#include "local_mp_amp_targets.h"
#include "local_mp_commands.h"
#include "local_mp_life.h"
#include "local_mp_cocoon_respawn.h"
#include "local_mp_cocoon_credit.h"
#include "local_mp_score_credit.h"
#include "collision.h"
#include "doors.h"
#include "maze.h"
#include "player.h"
#include "weapons.h"
#include "joypad.h"
#include "amp.h"
#include "avp_runtime.h"
#include "avp_sfx_ids.h"
#include "hud.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x);return 1;}}while(0)
s16 cur_level,new_level;
s32 new_x,new_y;
u8 panel_list[AVP_MAX_PANELS];
u32 levfx_ID;
u16 maze_width,maze_height;
u32 x_pos,y_pos,centre_angle;
s32 sin_ang,cos_ang;
volatile u32 joy_cur,joy_edge,frame_counter;
void (*x_read)(void);
s16 alien_bite,medpak,show_mt;
uintptr_t savegame;
AvpAmmoInfo ammo_info[6];
static unsigned acid_sound_events,cocoon_sound_events;
static unsigned private_acid_events;
static unsigned private_acid_by_player[AVP_LOCAL_MP_MAX_ACTORS];
static void private_acid_observer(void *user,unsigned player,unsigned level,
                                  int32_t x,int32_t y)
{
    (void)user;
    if(player>=AVP_LOCAL_MP_MAX_ACTORS || level!=3u ||
       x!=0x000a8000 || y!=0x000b8000)return;
    ++private_acid_events;
    ++private_acid_by_player[player];
}
static void acid_sound_observer(void *user,unsigned id)
{
    (void)user;
    if(id==AVP_FX_ACIDX)++acid_sound_events;
    if(id==AVP_FX_USECN)++cocoon_sound_events;
}
const AvpRuntimeOps *avp_runtime_ops(void)
{
    static const AvpRuntimeOps runtime={.play_sfx=acid_sound_observer};
    return &runtime;
}
s32 cos_d0(u16 a){(void)a;return 0;}
s32 sin_d0(u16 a){(void)a;return 0;}
void StartAla(unsigned id){(void)id;}
void KillAlar(void){}
u32 DoEffect(unsigned id){(void)id;return 0;}

u32 avp_music_placed_voice(unsigned a,unsigned b){(void)a;(void)b;return 0;}
u32 TFX(unsigned a){(void)a;return 0;}
void StopLoop(u32 a){(void)a;}

typedef struct Fixture {
    AvpMpNativeWorld worlds[2];
    AvpMpActorNativeState actors[4];
    unsigned tick_actors[4],tick_levels[2],renders[4];
    unsigned post_actors[4], post_observed_world[4];
    unsigned drawn_world;
    unsigned dying_mask;
    unsigned vent_mask; /* test-only world presence during an original duct fade */
    AvpMpLife respawn_life[4];
    unsigned death_view_snapshots[4];
    unsigned snapshot_pre_update_ok;
} Fixture;
static uint32_t frames[4][320u*228u];
static unsigned targeted_mode_visits;
static unsigned enemy_source_begins,enemy_source_ends,enemy_source_invalid;
static void enemy_source_observer(void *u,const AvpAmp *a,unsigned level,int entering)
{
    (void)u;
    if(!a || level!=3u || a->xpos!=0x000a8000 || a->ypos!=0x000b8000)
        ++enemy_source_invalid;
    if(entering)++enemy_source_begins;
    else ++enemy_source_ends;
}
/* Test ONLY: observable original AMP mode-callback ABI, not replacement AI. */
static void targeted_mode(AvpAmp *a)
{
    ++targeted_mode_visits;
    ++a->timer;
    player_energy=(s16)(player_energy-13);
}
static int choose_second(void *user,const AvpAmp *a,unsigned index,
                         AvpMpActorMask mask,const AvpMpActorNativeState *const actors[AVP_LOCAL_MP_MAX_ACTORS])
{
    (void)user;(void)a;(void)index;
    return (mask&2u)&&actors[1] ? 1 : -1;
}

static int choose_invalid(void *user,const AvpAmp *a,unsigned index,
                          AvpMpActorMask mask,const AvpMpActorNativeState *const actors[AVP_LOCAL_MP_MAX_ACTORS])
{(void)user;(void)a;(void)index;(void)mask;(void)actors;return -2;}
static int choose_living(void *user,const AvpAmp *a,unsigned index,
                         AvpMpActorMask mask,const AvpMpActorNativeState *const actors[AVP_LOCAL_MP_MAX_ACTORS])
{
    (void)user;(void)a;(void)index;
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++)if((mask&AVP_MP_ACTOR_BIT(p))&&actors[p]&&
        actors[p]->player.player_energy>0 && !actors[p]->player.game_over)
        return (int)p;
    return -1;
}
static int spawn_actor(void *u,unsigned p,unsigned species,AvpMpActorNativeState *out)
{
    Fixture *f=(Fixture *)u;
    if(p>=4 || species!= (unsigned)(f->actors[p].player.player_type==PT_HUMAN?0:
                 f->actors[p].player.player_type==PT_ALIEN?1:2))return 0;
    *out=f->actors[p];return 1;
}
static int spawn_world(void *u,unsigned campaign,unsigned level,AvpMpNativeWorld *out)
{
    Fixture *f=(Fixture *)u;
    if(campaign!=0 || level<3 || level>4)return 0;
    *out=f->worlds[level-3];return 1;
}
static void destroy_world(void *u,AvpMpNativeWorld *w){(void)u;(void)w;}
static int join_world(void *u,AvpMpNativeWorld *w,unsigned p,AvpMpActorNativeState *a)
{(void)u;(void)p;return avp_mp_native_world_valid(w)&&avp_mp_player_native_valid(&a->player);}
static void leave_world(void *u,AvpMpNativeWorld *w,unsigned p,AvpMpActorNativeState *a)
{(void)u;(void)w;(void)p;(void)a;}
static int prepare_p1(void *u,AvpMpActorNativeState *a,const AvpMpPlayerCommand *c)
{
    (void)u;(void)c;
    /* The actual host will copy its live original Jaguar-pad/PC aim state
     * here. This test deliberately leaves the original P1 bindings intact. */
    return avp_mp_player_native_valid(&a->player);
}
static int actor_world_present(void *u,unsigned p)
{
    Fixture *f=(Fixture *)u;
    return p<4u && !(f->vent_mask&(1u<<p)) && !avp_mp_life_busy(&f->respawn_life[p]);
}
static int step_actor(void *u,unsigned p)
{
    Fixture *f=(Fixture *)u;
    f->tick_actors[p]++;
    if(!actor_world_present(f,p))return 1;
    player_energy=(s16)(player_energy+2);
    update_wep(); /* original nonfiring MAZESCRN.S command */
    return 1;
}
/* Test the original world's presentation prepass even when the player
 * has no movement step. No replacement AMP simulation is used. */
static int snapshot_dying_views(void *u,AvpMpActorMask mask)
{
    Fixture *f=(Fixture *)u;
    unsigned w=(unsigned)(cur_level-3);
    if(w>=2 || avp_mp_actor_scope_active())return 0;
    for(unsigned p=0;p<4;p++)if((mask&(1u<<p)) &&
                                  (f->dying_mask&(1u<<p))){
        /* The callback must precede, not follow, the original world tick. */
        f->death_view_snapshots[p]++;
    }
    f->snapshot_pre_update_ok++;
    return 1;
}
static int step_world(void *u)
{
    Fixture *f=(Fixture *)u;
    unsigned w=(unsigned)(cur_level-3);
    AvpAmp *a=amp_req();
    if(w>=2||!a)return 0;
    f->tick_levels[w]++;
    ++counttime;
    a->creature=(u16)cur_level;
    inventory_table[2]++;
    SaveDoors();
    return 1;
}
static int step_post_actor(void *u,unsigned p)
{
    Fixture *f=(Fixture *)u;
    unsigned w=(unsigned)(cur_level-3);
    if(p>=4u||w>=2u)return 0;
    f->post_actors[p]++;
    f->post_observed_world[p]=f->tick_levels[w];
    if(!actor_world_present(f,p))return 1;
    /* Confirm the REAL player/weapon source globals belong to this actor,
     * with the post-world phase running after its world tick. */
    player_energy=(s16)(player_energy+3);
    ammo_info[0].cur=(u16)(ammo_info[0].cur+1u);
    return 1;
}
static int draw_actor(void *u,AvpMpNativeWorld *w,unsigned p,
                      AvpMpActorNativeState *actor,AvpLocalMpSourceFrame *out)
{
    Fixture *f=(Fixture *)u;
    unsigned i;
    if(p>=4 || cur_level!=(s16)w->map->level ||
       player_energy!=actor->player.player_energy)return 0;
    f->renders[p]++;
    f->drawn_world++;
    for(i=0;i<320u*228u;i++)frames[p][i]=(i>=320u*180u)?
        0x0000a000u+p:0x00001000u+(p<<8)+(unsigned)cur_level;
    out->pixels=frames[p];out->width=320u;out->height=228u;out->pitch=320u;
    return 1;
}
/* Actual session transaction and original HUD UseCocoon, with a synthetic
 * collision-approved join callback (not a retail map loading test). */
static unsigned cocoon_refuse;
static int cocoon_join(void *u,void *w,unsigned p,void *a)
{
    (void)u;(void)w;
    AvpMpActorNativeState *actor=a;
    if(actor->player.player_energy!=0 || actor->hudview.num_cocoons!=3 ||
       actor->hudview.cocoon_data[2].frame!=17)return 0;
    if(cocoon_refuse)return 0;
    actor->player.x_pos=(p&1u)?0x48000u:0x28000u;
    actor->player.y_pos=(p&1u)?0x18000u:0x38000u;
    return 1;
}
static void cocoon_destroy(void *u,void *w){(void)u;(void)w;}
static void cocoon_exit(void *u,void *w,unsigned p,void *a)
{(void)u;(void)w;(void)p;(void)a;}
/* Drive the actual stun_death mode under two independently bound actors. */
static int choose_cocoon_owner(void *u,const AvpAmp *a,unsigned index,
    AvpMpActorMask mask,const AvpMpActorNativeState *const actors[AVP_LOCAL_MP_MAX_ACTORS])
{
    const unsigned *slots=u;
    (void)a;(void)mask;(void)actors;
    if(index==slots[0])return 0;
    if(index==slots[1])return 67;
    return -1;
}
static int check_owned_cocoons(Fixture *f)
{
    AvpMpNativeScope scope={0};
    AvpMpActorNativeState a[2]={f->actors[1],f->actors[1]};
    AvpMpActorNativeState *roster[AVP_LOCAL_MP_MAX_ACTORS]={0};
    unsigned slots[2];
    roster[0]=&a[0];roster[67]=&a[1];
    CHECK(avp_mp_native_world_enter(&scope,&f->worlds[1]));
    for(unsigned i=0;i<2;i++){
        a[i].player.x_pos=0x11234;a[i].player.y_pos=0x23456;
        a[i].hudview.num_cocoons=0;
        memset(a[i].cocoon_refs,0,sizeof a[i].cocoon_refs);
        for(unsigned j=0;j<AVP_MAX_COCOONS;j++)a[i].hudview.cocoon_data[j].frame=AVP_COCOON_EMPTY;
        AvpAmp *physical=amp_req();
        slots[i]=(unsigned)(physical-amp_data);
        *physical=(AvpAmp){.xpos=0x11234,.ypos=0x23456,.creature=AC_HUMAN,
            .mode=stun_death,.timer=50,.animseq=AS_DEATH,.animframe=2};
    }
    CHECK(avp_mp_amp_step_targets(roster,AVP_MP_ACTOR_BIT(0)|AVP_MP_ACTOR_BIT(67),choose_cocoon_owner,slots));
    for(unsigned i=0;i<2;i++){
        CHECK(a[i].hudview.num_cocoons==1);
        CHECK(a[i].cocoon_refs[2].slot==slots[i]);
        CHECK(a[i].cocoon_refs[2].generation==avp_amp_slot_generation(slots[i]));
        CHECK(a[i].cocoon_refs[2].generation!=0);
        CHECK(amp_data[slots[i]].creature==AC_COCOON);
        a[i].hudview.cocoon_data[2].frame=17;
    }
    CHECK(avp_mp_native_world_leave(&scope,&f->worlds[1]));
    CHECK(avp_mp_native_world_enter(&scope,&f->worlds[1]));
    CHECK(avp_mp_native_actor_enter(&scope,&a[1]));
    AvpMpCocoonRef stale=a[1].cocoon_refs[2];stale.generation++;
    CHECK(!avp_mp_hatch_cocoon_ref(&cocoon_data[2],stale));
    CHECK(amp_data[slots[0]].creature==AC_COCOON && amp_data[slots[1]].creature==AC_COCOON);
    CHECK(avp_mp_hatch_cocoon_ref(&cocoon_data[2],a[1].cocoon_refs[2]));
    UseCocoon();
    CHECK(avp_mp_native_actor_leave(&scope,&a[1]));
    CHECK(a[1].cocoon_refs[2].generation==0);
    CHECK(amp_data[slots[0]].creature==AC_COCOON && amp_data[slots[1]].creature==AC_EGG);
    CHECK(avp_mp_native_actor_enter(&scope,&a[0]));
    CHECK(avp_mp_hatch_cocoon_ref(&cocoon_data[2],a[0].cocoon_refs[2]));
    UseCocoon();
    CHECK(avp_mp_native_actor_leave(&scope,&a[0]));
    CHECK(amp_data[slots[0]].creature==AC_EGG);
    CHECK(avp_mp_native_world_leave(&scope,&f->worlds[1]));
    puts("PASS: original stun_death assigns independent cocoon identities to slots 0 and 67; coincident sprites hatch independently; stale generation rejected");
    return 0;
}
typedef struct CreditFixture {
    unsigned slot;
    AvpMpCocoonCredit credit;
} CreditFixture;
static int choose_credited(void *u,const AvpAmp *a,unsigned slot,
    AvpMpActorMask mask,const AvpMpActorNativeState *const actors[AVP_LOCAL_MP_MAX_ACTORS])
{
    const CreditFixture *f=u;
    if(slot!=f->slot)return -1;
    return avp_mp_cocoon_credit_target(&f->credit,a,avp_amp_slot_generation(slot),mask,actors);
}
static int check_cocoon_credit(Fixture *f)
{
    AvpMpNativeScope scope={0};
    AvpMpActorNativeState a[2]={f->actors[1],f->actors[1]};
    AvpMpActorNativeState *roster[AVP_LOCAL_MP_MAX_ACTORS]={0};
    const AvpMpActorMask mask=AVP_MP_ACTOR_BIT(0)|AVP_MP_ACTOR_BIT(67);
    CreditFixture credit={0};
    CHECK(avp_mp_native_world_enter(&scope,&f->worlds[1]));
    for(unsigned i=0;i<2;i++){
        a[i].player.player_type=PT_ALIEN;a[i].player.player_energy=100;
        a[i].player.game_over=0;a[i].player.x_pos=0x11234;a[i].player.y_pos=0x23456;
        a[i].hudview.num_cocoons=0;a[i].hudview.use_cocoon=0;
        for(unsigned j=0;j<AVP_MAX_COCOONS;j++)a[i].hudview.cocoon_data[j].frame=AVP_COCOON_EMPTY;
    }
    roster[0]=&a[0];roster[67]=&a[1];
    AvpAmp *physical=amp_req();credit.slot=(unsigned)(physical-amp_data);
    *physical=(AvpAmp){.xpos=0x11234,.ypos=0x23456,.creature=AC_HUMAN,
        .mode=stun_mode,.timer=30,.energy=5,.flags=(1u<<AMP_STUN)};
    const u32 generation=avp_amp_slot_generation(credit.slot);
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++){
        const AvpMpActorNativeState *wide[AVP_LOCAL_MP_MAX_ACTORS]={0};wide[p]=&a[1];
        physical->energy=5;
        u32 before=avp_mp_cocoon_credit_before(physical,credit.slot);
        CHECK(before==generation && generation!=0);
        physical->energy=-1;
        avp_mp_cocoon_credit_after(&credit.credit,physical,credit.slot,before,p,PT_ALIEN);
        CHECK(avp_mp_cocoon_credit_target(&credit.credit,physical,generation,AVP_MP_ACTOR_BIT(p),wide)==(int)p);
        CHECK(avp_mp_cocoon_credit_target(&credit.credit,physical,generation+1u,AVP_MP_ACTOR_BIT(p),wide)==-3);
        CHECK(avp_mp_cocoon_credit_target(&credit.credit,physical,generation,0,wide)==AVP_MP_AMP_TARGET_NO_COCOON);
        avp_mp_cocoon_credit_after(&credit.credit,physical,credit.slot,0,(p+1u)%AVP_LOCAL_MP_MAX_ACTORS,PT_ALIEN);
        CHECK(credit.credit.actor_plus_one==p+1u);
    }
    CHECK(credit.credit.actor_plus_one==68u);
    /* The nearby non-attacker must not receive the cocoon while the owner
     * is out of the world. Original death animation still advances. */
    CHECK(avp_mp_amp_step_targets(roster,AVP_MP_ACTOR_BIT(0),choose_credited,&credit));
    CHECK(physical->mode==stun_death);
    CHECK(avp_mp_amp_step_targets(roster,AVP_MP_ACTOR_BIT(0),choose_credited,&credit));
    CHECK(avp_mp_amp_step_targets(roster,AVP_MP_ACTOR_BIT(0),choose_credited,&credit));
    CHECK(physical->animframe==2);
    int timer=physical->timer;u32 old_x=x_pos;s16 old_use=use_cocoon;
    CHECK(avp_mp_amp_step_targets(roster,AVP_MP_ACTOR_BIT(0),choose_credited,&credit));
    CHECK(physical->timer==timer-1 && physical->creature==AC_HUMAN && !a[0].hudview.num_cocoons);
    CHECK(x_pos==old_x && use_cocoon==old_use);
    /* Owner re-enters while the original timer permits it. Both actors
     * occupy identical coordinates; only actor 67 receives the HUD entry. */
    CHECK(avp_mp_amp_step_targets(roster,mask,choose_credited,&credit));
    CHECK(physical->creature==AC_COCOON && a[1].hudview.num_cocoons==1 && !a[0].hudview.num_cocoons);
    CHECK(a[1].cocoon_refs[2].generation==generation);
    /* Non-Alien lethal blow has no recipient and expires normally. */
    physical=amp_req();credit.slot=(unsigned)(physical-amp_data);
    *physical=(AvpAmp){.xpos=0x11234,.ypos=0x23456,.creature=AC_HUMAN,
        .mode=stun_mode,.timer=30,.energy=5,.flags=(1u<<AMP_STUN)};
    u32 before=avp_mp_cocoon_credit_before(physical,credit.slot);
    physical->energy=0;avp_mp_cocoon_credit_after(&credit.credit,physical,credit.slot,before,0,PT_HUMAN);
    CHECK(credit.credit.generation==before && !credit.credit.actor_plus_one);
    CHECK(avp_mp_amp_step_targets(roster,mask,choose_credited,&credit));
    CHECK(physical->mode==stun_death);
    physical->animframe=2;physical->timer=1;
    CHECK(avp_mp_amp_step_targets(roster,mask,choose_credited,&credit));
    CHECK(physical->creature==AC_HUMAN && physical->host_static && !a[0].hudview.num_cocoons && a[1].hudview.num_cocoons==1);
    CHECK(avp_mp_native_world_leave(&scope,&f->worlds[1]));
    puts("PASS: lethal stunned-Marine credit all 68 slots; absent owner timer, coincident non-owner isolation, non-Alien expiry and stale generation rejection");
    return 0;
}
typedef struct ScoreFixture {
    AvpMpScoreCredit credit;
    AvpMpActorNativeState *actors[AVP_LOCAL_MP_MAX_ACTORS];
    unsigned slot,target,awards;
} ScoreFixture;
static int choose_score_target(void *u,const AvpAmp *a,unsigned slot,
    AvpMpActorMask mask,const AvpMpActorNativeState *const actors[AVP_LOCAL_MP_MAX_ACTORS])
{
    ScoreFixture *f=u;(void)a;(void)mask;(void)actors;
    return slot==f->slot?(int)f->target:-1;
}
static int score_owner_fixture(void *u,const AvpAmp *a,unsigned slot,AvpMpActorNativeState **out)
{
    ScoreFixture *f=u;(void)a;
    if(slot!=f->slot)return 0;
    int tracked=avp_mp_score_credit_take(&f->credit,avp_amp_slot_generation(slot),f->actors,out);
    f->awards+=(unsigned)tracked;
    return tracked;
}
static int check_enemy_score_credit(Fixture *f)
{
    AvpMpNativeScope scope={0};
    CHECK(avp_mp_native_world_enter(&scope,&f->worlds[1]));
    const s16 species[]={PT_HUMAN,PT_ALIEN,PT_PREDATOR,PT_PREDATOR,PT_PREDATOR,PT_PREDATOR,PT_PREDATOR};
    const u16 creatures[]={AC_HUMAN,AC_HUMAN,AC_ALIEN,AC_ALIEN,AC_ALIEN,AC_ALIEN,AC_ALIEN};
    const u16 attack_flags[]={0,0,1u<<AMP_CLOSEHIT,0,1u<<AMP_INVHIT,1u<<AMP_INVHIT,0};
    const s32 expected[]={35000,50000,40000,35000,10000,0,30000};
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++)for(unsigned k=0;k<7;k++){
        AvpMpActorNativeState owner=f->actors[0],target=f->actors[0];
        AvpMpActorNativeState *roster[AVP_LOCAL_MP_MAX_ACTORS]={0};
        ScoreFixture credit={0};
        owner.player.player_type=species[k];owner.player.score=k==5?100:30000;
        owner.player.player_energy=100;owner.player.game_over=0;
        target.player.player_type=PT_HUMAN;target.player.score=1234;
        target.player.player_energy=100;target.player.game_over=0;
        target.player.x_pos=0x60000;target.player.y_pos=0x60000;
        credit.target=(p+1u)%AVP_LOCAL_MP_MAX_ACTORS;
        credit.actors[p]=&owner;roster[credit.target]=&target;
        AvpMpActorMask mask=AVP_MP_ACTOR_BIT(credit.target);
        if(k&1u){roster[p]=&owner;mask|=AVP_MP_ACTOR_BIT(p);}
        AvpAmp *a=amp_req();credit.slot=(unsigned)(a-amp_data);
        *a=(AvpAmp){.xpos=0x18000,.ypos=0x18000,.creature=creatures[k],
            .mode=chase_player,.energy=5,.oldenergy=5,.flags=(1u<<AMP_KILLABLE)};
        u32 before=avp_mp_score_credit_before(a,credit.slot);
        CHECK(before!=0);
        a->energy=2;a->flags|=(1u<<AMP_PHIT);
        avp_mp_score_credit_after(&credit.credit,a,credit.slot,before,credit.target,PT_HUMAN);
        CHECK(!credit.credit.generation);
        before=avp_mp_score_credit_before(a,credit.slot);
        a->energy=0;a->flags|=(u16)((1u<<AMP_PHIT)|attack_flags[k]);
        avp_mp_score_credit_after(&credit.credit,a,credit.slot,before,p,species[k]);
        CHECK(credit.credit.actor_plus_one==p+1u);
        /* A second hit on a corpse and a stale generation cannot steal credit. */
        CHECK(!avp_mp_score_credit_before(a,credit.slot));
        avp_mp_score_credit_after(&credit.credit,a,credit.slot,0,credit.target,PT_HUMAN);
        AvpMpActorNativeState *wrong=NULL;
        CHECK(!avp_mp_score_credit_take(&credit.credit,before+1u,credit.actors,&wrong));
        CHECK(!wrong && credit.credit.actor_plus_one==p+1u);
        if(k==6)owner.player.player_type=PT_HUMAN; /* discard incompatible old-species award */
        const s32 global_score=score;const s16 global_species=player_type;
        for(unsigned tick=0;tick<20 && !credit.awards;tick++){
            CHECK(avp_mp_amp_step_targets_with_score(roster,mask,
                choose_score_target,&credit,NULL,NULL,NULL,NULL,score_owner_fixture));
            CHECK(target.player.score==1234 && score==global_score && player_type==global_species);
        }
        CHECK(credit.awards==1 && !credit.credit.generation);
        CHECK(owner.player.score==expected[k]);
        CHECK(avp_mp_amp_step_targets_with_score(roster,mask,
                choose_score_target,&credit,NULL,NULL,NULL,NULL,score_owner_fixture));
        CHECK(owner.player.score==expected[k] && credit.awards==1);
        a->mode=NULL;a->host_static=0;a->aux_ptr=NULL;
        amp_release(credit.slot+1u);
    }
    CHECK(avp_mp_native_world_leave(&scope,&f->worlds[1]));
    puts("PASS: 476 native death-score cases across all 68 slots; Marine, Alien, Predator melee/ranged/cloaked penalties and clamp; absent/present owner, species-change discard; non-owner untouched; no duplicates");
    return 0;
}
/* Exercise all five native egg destruction modes via actual opening and
 * facehugger-release transitions. The target is deliberately not the killer. */
static int check_egg_score_credit(Fixture *f)
{
    AvpMpNativeScope scope={0};
    AvpMpAmpNativeState baseline;
    CHECK(avp_mp_native_world_enter(&scope,&f->worlds[1]));
    CHECK(avp_mp_amp_native_capture(&baseline));
    static const AvpAmpTemplate templates[5]={[4]={.creature=AC_FACEHUG,.energy=20}};
    avp_amp_bind_templates(templates,5);
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++)for(unsigned k=0;k<5;k++){
        CHECK(avp_mp_amp_native_restore(&baseline));
        AvpMpActorNativeState owner=f->actors[0],target=f->actors[0];
        AvpMpActorNativeState *roster[AVP_LOCAL_MP_MAX_ACTORS]={0};
        ScoreFixture credit={0};
        owner.player.player_type=k==0?PT_HUMAN:PT_PREDATOR;
        owner.player.score=1000;owner.player.player_energy=900;owner.player.game_over=0;
        target.player.player_type=PT_HUMAN;target.player.score=1234;
        target.player.player_energy=900;target.player.game_over=0;
        target.player.x_pos=target.player.y_pos=0x28000;
        credit.target=(p+1u)%AVP_LOCAL_MP_MAX_ACTORS;
        credit.actors[p]=&owner;roster[credit.target]=&target;
        AvpMpActorMask mask=AVP_MP_ACTOR_BIT(credit.target);
        AvpAmp *a=amp_req();credit.slot=(unsigned)(a-amp_data);
        *a=(AvpAmp){.xpos=0x28000,.ypos=0x28000,.creature=AC_EGG,
            .astype=3,.mode=eggwait,.energy=20,.oldenergy=20,.ldir=20,.flags=1u<<AMP_KILLABLE};
        /* k=0: closed destruction, k=1: first opening frame,
         * k=2: opening continuation, k=3: wait, k=4: spent egg. */
        if(k){
            unsigned frames=k==1?1:k==2?2:k==3?5:27;
            for(unsigned t=0;t<frames;t++){
                CHECK(avp_mp_amp_step_targets_with_score(roster,mask,choose_score_target,
                    &credit,NULL,NULL,NULL,NULL,score_owner_fixture));
                CHECK(!credit.awards && a->energy==20 && a->mode);
            }
        }else a->ldir=0;
        u32 before=avp_mp_score_credit_before(a,credit.slot);
        CHECK(before);
        a->energy=0;a->flags|=(u16)((1u<<AMP_PHIT)|(k==2?(1u<<AMP_CLOSEHIT):0)|
                                  (k>=3?(1u<<AMP_INVHIT):0));
        avp_mp_score_credit_after(&credit.credit,a,credit.slot,before,p,owner.player.player_type);
        CHECK(avp_mp_amp_native_egg_score_due(a));
        const s32 global_score=score;const s16 global_species=player_type;
        /* Even if the chosen target is Alien the dead egg must be resolved. */
        target.player.player_type=PT_ALIEN;
        CHECK(avp_mp_amp_step_targets_with_score(roster,mask,choose_score_target,
            &credit,NULL,NULL,NULL,NULL,score_owner_fixture));
        const s32 expected=k==0?1300:k==1?1150:k==2?1300:400;
        CHECK(credit.awards==1 && !credit.credit.generation);
        CHECK(owner.player.score==expected && target.player.score==1234);
        CHECK(score==global_score && player_type==global_species);
        CHECK(a->host_static && !a->mode && a->astype==56 && a->animframe==5);
        CHECK(avp_mp_amp_step_targets_with_score(roster,mask,choose_score_target,
            &credit,NULL,NULL,NULL,NULL,score_owner_fixture));
        CHECK(credit.awards==1 && owner.player.score==expected);
    }
    /* A lethal hit that starts opening is not the destruction frame.
     * Preserve ownership during the intervening native opening decision. */
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++){
        CHECK(avp_mp_amp_native_restore(&baseline));
        AvpMpActorNativeState owner=f->actors[0],target=f->actors[0];
        AvpMpActorNativeState *roster[AVP_LOCAL_MP_MAX_ACTORS]={0};
        ScoreFixture credit={0};
        owner.player.player_type=PT_PREDATOR;owner.player.score=1000;
        target.player.player_type=PT_HUMAN;target.player.score=1234;
        target.player.player_energy=900;target.player.game_over=0;
        target.player.x_pos=target.player.y_pos=0x28000;
        credit.target=(p+1u)%AVP_LOCAL_MP_MAX_ACTORS;
        credit.actors[p]=&owner;roster[credit.target]=&target;
        AvpMpActorMask mask=AVP_MP_ACTOR_BIT(credit.target);
        AvpAmp *a=amp_req();credit.slot=(unsigned)(a-amp_data);
        *a=(AvpAmp){.xpos=0x28000,.ypos=0x28000,.creature=AC_EGG,
            .astype=3,.mode=eggwait,.energy=20,.ldir=20,.flags=1u<<AMP_KILLABLE};
        u32 before=avp_mp_score_credit_before(a,credit.slot);
        a->energy=0;a->flags|=1u<<AMP_PHIT;
        avp_mp_score_credit_after(&credit.credit,a,credit.slot,before,p,PT_PREDATOR);
        CHECK(!avp_mp_amp_native_egg_score_due(a));
        CHECK(avp_mp_amp_step_targets_with_score(roster,mask,choose_score_target,
            &credit,NULL,NULL,NULL,NULL,score_owner_fixture));
        CHECK(!credit.awards && credit.credit.actor_plus_one==p+1u && owner.player.score==1000);
        CHECK(avp_mp_amp_native_egg_score_due(a));
        CHECK(avp_mp_amp_step_targets_with_score(roster,mask,choose_score_target,
            &credit,NULL,NULL,NULL,NULL,score_owner_fixture));
        CHECK(credit.awards==1 && owner.player.score==1150 && target.player.score==1234);
        CHECK(a->host_static && a->astype==56);
    }
    /* Queen death is a campaign state transition, not a do_score call. */
    CHECK(avp_mp_amp_native_restore(&baseline));
    AvpMpActorNativeState target=f->actors[0];
    target.player.player_type=PT_HUMAN;target.player.score=1234;
    target.player.player_energy=900;target.player.game_over=0;
    AvpMpActorNativeState *roster[AVP_LOCAL_MP_MAX_ACTORS]={&target};
    ScoreFixture credit={0};
    AvpAmp *a=amp_req();credit.slot=(unsigned)(a-amp_data);
    *a=(AvpAmp){.creature=AC_AQUEEN,.astype=50,.energy=0,.flags=1u<<AMP_PHIT};
    lockxxx(a);
    for(unsigned tick=0;tick<8;tick++){
        CHECK(!avp_mp_amp_native_death_score_due(a));
        CHECK(avp_mp_amp_step_targets_with_score(roster,AVP_MP_ACTOR_BIT(0),choose_score_target,
            &credit,NULL,NULL,NULL,NULL,score_owner_fixture));
        CHECK(target.player.score==1234 && !credit.awards);
    }
    CHECK(a->astype==57);
    avp_amp_set_queen_kill_score(1);
    avp_amp_mp_set_campaign_type(PT_HUMAN);
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++){
        CHECK(avp_mp_amp_native_restore(&baseline));
        AvpMpActorNativeState killer=f->actors[0],other=f->actors[0];
        killer.player.player_type=PT_PREDATOR;killer.player.score=1000000;
        other.player.player_type=PT_HUMAN;other.player.score=1234;
        other.player.player_energy=900;other.player.game_over=0;other.access_level=9;
        AvpMpActorNativeState *members[AVP_LOCAL_MP_MAX_ACTORS]={0};
        ScoreFixture c={0};c.target=(p+1u)%AVP_LOCAL_MP_MAX_ACTORS;
        c.actors[p]=&killer;members[c.target]=&other;
        AvpAmp *q=amp_req();c.slot=(unsigned)(q-amp_data);
        *q=(AvpAmp){.creature=AC_AQUEEN,.astype=50,.energy=3000,.flags=1u<<AMP_KILLABLE};
        lockxxx(q);
        u32 before=avp_mp_score_credit_before(q,c.slot);q->energy=0;
        q->flags|=1u<<AMP_PHIT;
        avp_mp_score_credit_after(&c.credit,q,c.slot,before,p,PT_PREDATOR);
        for(unsigned i=0;i<8;i++)CHECK(avp_mp_amp_step_targets_with_score(members,AVP_MP_ACTOR_BIT(c.target),choose_score_target,&c,NULL,NULL,NULL,NULL,score_owner_fixture));
        CHECK(c.awards==1 && killer.player.score==1100000 && other.player.score==1234 && q->astype==57 && !q->host_static);
        other.access_level=10;
        for(unsigned i=0;i<12 && q->energy!=1000;i++)CHECK(avp_mp_amp_step_targets_with_score(members,AVP_MP_ACTOR_BIT(c.target),choose_score_target,&c,NULL,NULL,NULL,NULL,score_owner_fixture));
        CHECK(q->energy==1000 && c.awards==1 && killer.player.score==1100000);
        before=avp_mp_score_credit_before(q,c.slot);q->energy=0;q->flags|=1u<<AMP_PHIT;
        avp_mp_score_credit_after(&c.credit,q,c.slot,before,p,PT_PREDATOR);
        for(unsigned i=0;i<10;i++)CHECK(avp_mp_amp_step_targets_with_score(members,AVP_MP_ACTOR_BIT(c.target),choose_score_target,&c,NULL,NULL,NULL,NULL,score_owner_fixture));
        CHECK(c.awards==2 && killer.player.score==1150000 && other.player.score==1234 && q->host_static);
    }
    avp_amp_mp_set_campaign_type(-1);avp_amp_set_queen_kill_score(0);
    puts("PASS: Queen score 100000+50000 ranged Predator across 68 absent Predator attacker slots, original Marine campaign progression and non-owner score preserved");
    avp_amp_bind_templates(NULL,0);
    CHECK(avp_mp_amp_native_restore(&baseline));
    CHECK(avp_mp_native_world_leave(&scope,&f->worlds[1]));
    puts("PASS: 408 native egg score cases across 68 slots and five destruction modes plus delayed opening; non-owner untouched; Queen death does not award score");
    return 0;
}
/* Actual native player_weapon, disc/flame modes, bolt child creation and
 * explosion AreaDamage, followed by the real scoped death score visitor. */
typedef struct DelayedFixture {
    AvpMpScoreCredit launched[AVP_NUM_AMPS],killed[AVP_NUM_AMPS];
    AvpMpDelayedScoreWatch watch;
    AvpMpActorNativeState *actors[AVP_LOCAL_MP_MAX_ACTORS];
    unsigned shooter,target,child_slot,awards;
} DelayedFixture;
static void delayed_spawn(void *u,const AvpAmp *a)
{
    DelayedFixture *d=u;unsigned slot=(unsigned)(a-amp_data);
    avp_mp_projectile_credit_register(&d->launched[slot],slot,d->shooter,player_type);
}
static void delayed_child(void *u,const AvpAmp *p,const AvpAmp *e)
{
    DelayedFixture *d=u;unsigned slot=(unsigned)(p-amp_data),child=(unsigned)(e-amp_data);
    const AvpMpScoreCredit *c=&d->launched[slot];
    if(avp_mp_score_credit_matches(c,avp_amp_slot_generation(slot))){
        avp_mp_projectile_credit_register(&d->launched[child],child,c->actor_plus_one-1u,c->species);
        d->child_slot=child;
    }
}
static void delayed_scope(void *u,const AvpAmp *a,unsigned level,int entering)
{
    DelayedFixture *d=u;unsigned slot=(unsigned)(a-amp_data);(void)level;
    if(entering)avp_mp_delayed_score_begin(&d->watch,&d->launched[slot],slot,amp_data);
    else avp_mp_delayed_score_end(&d->watch,d->killed,amp_data);
}
static int delayed_target(void *u,const AvpAmp *a,unsigned slot,
    AvpMpActorMask mask,const AvpMpActorNativeState *const actors[AVP_LOCAL_MP_MAX_ACTORS])
{
    DelayedFixture *d=u;(void)a;(void)mask;(void)actors;
    return avp_mp_score_credit_matches(&d->launched[slot],avp_amp_slot_generation(slot)) ||
        avp_mp_score_credit_matches(&d->killed[slot],avp_amp_slot_generation(slot)) ? (int)d->target:-1;
}
static int delayed_owner(void *u,const AvpAmp *a,unsigned slot,AvpMpActorNativeState **out)
{
    DelayedFixture *d=u;
    if(avp_mp_amp_native_barrel_score_due(a))
        avp_mp_barrel_credit_preserve(&d->launched[slot],&d->killed[slot],avp_amp_slot_generation(slot));
    int tracked=avp_mp_score_credit_take(&d->killed[slot],avp_amp_slot_generation(slot),d->actors,out);
    d->awards+=(unsigned)tracked;return tracked;
}
static int check_delayed_score(Fixture *f)
{
    AvpMpNativeScope scope={0};
    CHECK(avp_mp_native_world_enter(&scope,&f->worlds[1]));
    /* Independent world/slot allocation state for each scenario. */
    AvpMpAmpNativeState baseline;
    CHECK(avp_mp_amp_native_capture(&baseline));
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++)for(unsigned k=0;k<5;k++){
        CHECK(avp_mp_amp_native_restore(&baseline));
        DelayedFixture d={0};
        AvpMpActorNativeState owner=f->actors[0],target=f->actors[0];
        AvpMpActorNativeState *roster[AVP_LOCAL_MP_MAX_ACTORS]={0};
        d.shooter=p;d.target=(p+1u)%AVP_LOCAL_MP_MAX_ACTORS;d.child_slot=AVP_NUM_AMPS;
        owner.player.player_type=k==1?PT_HUMAN:PT_PREDATOR;owner.player.score=40000;
        owner.player.player_energy=900;owner.player.game_over=0;
        target.player.player_type=PT_HUMAN;target.player.score=1234;
        target.player.player_energy=900;target.player.game_over=0;
        target.player.x_pos=target.player.y_pos=0x48000;
        roster[d.target]=&target;d.actors[p]=&owner;
        const unsigned victims=k==3?2u:1u;
        unsigned slots[2];
        for(unsigned i=0;i<victims;i++){
            AvpAmp *v=amp_req();slots[i]=(unsigned)(v-amp_data);
            *v=(AvpAmp){.xpos=0x28000+(s32)(i*0x10000),.ypos=0x28000,
                .creature=AC_ALIEN,.mode=chase_player,.energy=5,.oldenergy=5,.flags=1u<<AMP_KILLABLE};
            amp_setgrid(v);
        }
        avp_amp_set_mp_projectile_hooks(delayed_spawn,NULL,delayed_child,NULL,&d);
        const s16 old_type=player_type;const u16 old_invis=invisflag;
        const u32 old_x=x_pos,old_y=y_pos;
        player_type=owner.player.player_type;invisflag=k==2?(1u<<AMP_INVHIT):0;
        x_pos=y_pos=0x28000;
        AvpAmp *projectile=player_weapon(0x4000,0,k==1?1u:k>=2?2u:0u,0,0,0);
        unsigned projectile_slot=(unsigned)(projectile-amp_data);
        CHECK(d.launched[projectile_slot].actor_plus_one==p+1u);
        player_type=old_type;invisflag=old_invis;x_pos=old_x;y_pos=old_y;
        projectile->xpos=projectile->ypos=0x28000;
        projectile->xvector=k==3?0:0x1000;projectile->yvector=0;
        projectile->timer=0;projectile->mode=k==0||k==4?discmove:flame_on;
        if(k==4){ /* invalid generation: the old launcher cannot own a reused slot */
            d.launched[projectile_slot].generation++;
            CHECK(!avp_mp_score_credit_matches(&d.launched[projectile_slot],avp_amp_slot_generation(projectile_slot)));
            delayed_scope(&d,projectile,4,1);discmove(projectile);delayed_scope(&d,projectile,4,0);
            CHECK(amp_data[slots[0]].energy<=0 && !d.killed[slots[0]].actor_plus_one);
        }else{
            for(unsigned tick=0;tick<32 && d.awards<victims;tick++){
                CHECK(avp_mp_amp_step_targets_with_score(roster,AVP_MP_ACTOR_BIT(d.target),
                    delayed_target,&d,NULL,NULL,delayed_scope,NULL,delayed_owner));
                CHECK(target.player.score==1234);
            }
            CHECK(d.awards==victims);
            CHECK(owner.player.score==(k==1?50000:k==2?20000:k==3?50000:45000));
            if(k==3)CHECK(d.child_slot<AVP_NUM_AMPS && d.launched[d.child_slot].actor_plus_one==p+1u &&
                d.launched[d.child_slot].species==PT_PREDATOR);
        }
        avp_amp_set_mp_projectile_hooks(NULL,NULL,NULL,NULL,NULL);
    }
    CHECK(avp_mp_amp_native_restore(&baseline));
    CHECK(avp_mp_native_world_leave(&scope,&f->worlds[1]));
    puts("PASS: 340 delayed projectile cases across all 68 slots; disc, flame, cloaked bolt, two-victim bolt splash, stale generation; absent shooter and native scores");
    return 0;
}
/* Real drum/gas destruction modes and two successive native blasts. */
static int check_barrel_chain_score(Fixture *f)
{
    AvpMpNativeScope scope={0};
    CHECK(avp_mp_native_world_enter(&scope,&f->worlds[1]));
    AvpMpAmpNativeState baseline;
    CHECK(avp_mp_amp_native_capture(&baseline));
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++)for(unsigned k=0;k<2;k++){
        CHECK(avp_mp_amp_native_restore(&baseline));
        DelayedFixture d={0};
        AvpMpActorNativeState owner=f->actors[0],target=f->actors[0];
        AvpMpActorNativeState *roster[AVP_LOCAL_MP_MAX_ACTORS]={0};
        d.shooter=p;d.target=(p+1u)%AVP_LOCAL_MP_MAX_ACTORS;d.child_slot=AVP_NUM_AMPS;
        owner.player.player_type=k?PT_PREDATOR:PT_HUMAN;owner.player.score=40000;
        owner.player.player_energy=900;owner.player.game_over=0;
        target.player.player_type=PT_HUMAN;target.player.score=1234;
        target.player.player_energy=900;target.player.game_over=0;
        target.player.x_pos=target.player.y_pos=0x48000;
        roster[d.target]=&target;d.actors[p]=&owner;
        unsigned slots[3];
        for(unsigned i=0;i<3;i++){
            AvpAmp *a=amp_req();slots[i]=(unsigned)(a-amp_data);
            *a=(AvpAmp){.xpos=0x28000+(s32)(i*0x10000),.ypos=0x28000,
                .creature=i==2?AC_ALIEN:(i==k?AC_DRUM:AC_GAS),
                .mode=i==2?chase_player:avp_amp_builtin_mode_for_def(i==k?20u:22u),
                .energy=5,.oldenergy=5,.flags=1u<<AMP_KILLABLE};
            amp_setgrid(a);
        }
        avp_amp_set_mp_projectile_hooks(delayed_spawn,NULL,delayed_child,NULL,&d);
        /* Simulate the direct weapon-pass boundary; subsequent destruction,
         * area damage and score execute native modes. */
        AvpAmp *a=&amp_data[slots[0]];
        u32 before=avp_mp_score_credit_before(a,slots[0]);
        a->energy=-1;a->flags|=(1u<<AMP_PHIT)|(k?(1u<<AMP_INVHIT):0u);
        avp_mp_score_credit_after(&d.killed[slots[0]],a,slots[0],before,p,owner.player.player_type);
        for(unsigned tick=0;tick<40 && d.awards<3u;tick++){
            CHECK(avp_mp_amp_step_targets_with_score(roster,AVP_MP_ACTOR_BIT(d.target),
                delayed_target,&d,NULL,NULL,delayed_scope,NULL,delayed_owner));
            CHECK(target.player.score==1234);
        }
        CHECK(d.awards==3u);
        CHECK(owner.player.score==(k?19800:50100));
        CHECK(d.child_slot<AVP_NUM_AMPS && d.launched[d.child_slot].actor_plus_one==p+1u);
        avp_amp_set_mp_projectile_hooks(NULL,NULL,NULL,NULL,NULL);
    }
    CHECK(avp_mp_amp_native_restore(&baseline));
    CHECK(avp_mp_native_world_leave(&scope,&f->worlds[1]));
    puts("PASS: 136 drum/gas chain cases across all 68 actor slots; two successive native blasts, original barrel and Alien score, cloak penalty, absent owner, non-owner untouched");
    return 0;
}
static int check_cross_world_cocoon(Fixture *f)
{
    AvpMpSession s={0};
    AvpMpActorNativeState actors[AVP_LOCAL_MP_MAX_ACTORS];
    AvpMpActorNativeState before,host_before,host_after;
    CHECK(avp_mp_actor_native_capture(&host_before));
    avp_local_mp_defaults(&s.setup);
    s.setup.players=4;s.setup.bot_count=64;s.running=1;
    s.backend.enter_world=cocoon_join;s.backend.exit_world=cocoon_exit;
    s.worlds[0]=(AvpMpActiveWorld){s.setup.campaign,3,AVP_MP_ACTOR_VALID_MASK,&f->worlds[0],0};
    s.worlds[1]=(AvpMpActiveWorld){s.setup.campaign,4,0,&f->worlds[1],0};
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++){
        actors[p]=f->actors[1];
        actors[p].player.player_energy=0;actors[p].player.max_energy=900;
        actors[p].player.player_dead=actors[p].player.game_over=actors[p].player.key_lock=1;
        actors[p].player.score=1000u+p;
        actors[p].hudview.num_cocoons=3;
        actors[p].hudview.cocoon_data[0]=(AvpCocoonState){7,12,3,0x18000,0x28000};
        actors[p].hudview.cocoon_data[1]=(AvpCocoonState){13,34,3,0x28000,0x18000};
        actors[p].hudview.cocoon_data[2]=(AvpCocoonState){17,56,4,0x21234,0x34567};
        actors[p].hudview.use_cocoon=1;
        s.player[p]=&actors[p];s.setup.level[p]=3;
    }
    /* A distinct same-cell cocoon must remain untouched. Allocate through
     * the real allocator, not by writing into a free AMP slot. */
    AvpMpNativeScope scope={0};
    CHECK(avp_mp_native_world_enter(&scope,&f->worlds[1]));
    AvpAmp *decoy=amp_req();
    const unsigned decoy_slot=(unsigned)(decoy-amp_data);
    *decoy=(AvpAmp){.xpos=0x22345,.ypos=0x35678,.creature=AC_COCOON,
        .astype=18,.animseq=AS_STAND,.host_static=1};
    CHECK(avp_mp_native_world_leave(&scope,&f->worlds[1]));
    const AvpAmp decoy_before=f->worlds[1].amp.actors[decoy_slot];
    const unsigned grid=3u*64u+2u,obj=3u*128u+4u;
    /* Keep the source context allocated during the last transfer. */
    s.backend.destroy_world=cocoon_destroy;
    for(unsigned p=0;p<AVP_LOCAL_MP_MAX_ACTORS;p++){
        AvpMpRespawnPlan plan;
        CHECK(avp_mp_respawn_plan(&actors[p],0,s.setup.campaign,0,&plan));
        CHECK(plan.kind==AVP_MP_RESPAWN_COCOON && plan.target_level==4);
        CHECK(avp_mp_native_world_enter(&scope,&f->worlds[1]));
        AvpAmp *physical=amp_req();
        const unsigned slot=(unsigned)(physical-amp_data);
        CHECK(slot!=decoy_slot);
        *physical=(AvpAmp){.xpos=0x21234,.ypos=0x34567,.creature=AC_COCOON,
            .astype=18,.animseq=AS_STAND,.host_static=1};
        collmap[grid]=(u16)((p&1u)?decoy_slot+1u:slot+1u);
        unsigned owner=(p&1u)?decoy_slot+1u:slot+1u;
        objmap[obj]=(u8)(owner>>8);objmap[obj+1]=(u8)owner;
        CHECK(avp_mp_native_world_leave(&scope,&f->worlds[1]));
        const AvpAmp physical_before=f->worlds[1].amp.actors[slot];
        actors[p].cocoon_refs[2]=(AvpMpCocoonRef){f->worlds[1].amp.slot_generation[slot],slot};
        actors[p].cocoon_refs[0]=(AvpMpCocoonRef){101u,9u};
        actors[p].cocoon_refs[1]=(AvpMpCocoonRef){102u,10u};
        before=actors[p];
        unsigned sounds=cocoon_sound_events;
        new_level=12;new_x=123;new_y=456;
        cocoon_refuse=1;
        CHECK(avp_mp_cocoon_respawn_transfer(&s,p,&plan)==0);
        CHECK(!memcmp(&before,&actors[p],sizeof before));
        CHECK(s.setup.level[p]==3 && cocoon_sound_events==sounds);
        CHECK(!memcmp(&physical_before,&f->worlds[1].amp.actors[slot],sizeof physical_before));
        cocoon_refuse=0;
        CHECK(avp_mp_cocoon_respawn_transfer(&s,p,&plan)==1);
        CHECK(s.setup.level[p]==4 && cocoon_sound_events==sounds+1);
        CHECK(actors[p].player.player_energy==900 && actors[p].player.score==(s32)(1000u+p));
        CHECK(!actors[p].player.player_dead && !actors[p].player.game_over && !actors[p].player.key_lock);
        CHECK(actors[p].player.x_pos==((p&1u)?0x48000u:0x28000u));
        CHECK(actors[p].player.y_pos==((p&1u)?0x18000u:0x38000u));
        const AvpAmp *hatched=&f->worlds[1].amp.actors[slot];
        CHECK(hatched->creature==AC_EGG && hatched->astype==56 && hatched->animframe==5);
        CHECK(hatched->host_static && !hatched->mode && hatched->xpos==0x28000 && hatched->ypos==0x38000);
        CHECK(!memcmp(&decoy_before,&f->worlds[1].amp.actors[decoy_slot],sizeof decoy_before));
        CHECK(f->worlds[1].amp.collmap[grid]==((p&1u)?decoy_slot+1u:0u));
        CHECK((((unsigned)f->worlds[1].amp.objmap[obj]<<8)|f->worlds[1].amp.objmap[obj+1])==((p&1u)?decoy_slot+1u:0u));
        CHECK(actors[p].hudview.num_cocoons==2 && !actors[p].hudview.use_cocoon);
        CHECK(!actors[p].cocoon_refs[0].generation && actors[p].cocoon_refs[1].generation==101u &&
              actors[p].cocoon_refs[2].generation==102u && actors[p].cocoon_refs[2].slot==10u);
        CHECK(!memcmp(&actors[p].hudview.cocoon_data[2],&before.hudview.cocoon_data[1],sizeof(AvpCocoonState)));
        CHECK(!memcmp(&actors[p].hudview.cocoon_data[1],&before.hudview.cocoon_data[0],sizeof(AvpCocoonState)));
        CHECK(actors[p].hudview.cocoon_data[0].frame!=17);
        CHECK(!memcmp(&actors[p].weapon,&before.weapon,sizeof before.weapon));
        CHECK(new_level==12 && new_x==123 && new_y==456);
        CHECK(avp_mp_cocoon_respawn_transfer(&s,p,&plan)==0 && cocoon_sound_events==sounds+1);
        CHECK(avp_mp_actor_native_capture(&host_after));
        CHECK(!memcmp(&host_before,&host_after,sizeof host_before));
        if(p+1u<AVP_LOCAL_MP_MAX_ACTORS)CHECK(actors[p+1u].hudview.num_cocoons==3);
    }
    CHECK(s.worlds[1].member_mask==AVP_MP_ACTOR_VALID_MASK);
    /* Ambiguous identical coordinates and missing matches are conservative
     * no-ops; a valid unique same-world hatch uses the same helper. */
    CHECK(avp_mp_native_world_enter(&scope,&f->worlds[1]));
    CHECK(avp_mp_native_actor_enter(&scope,&actors[0]));
    AvpCocoonState c={17,0,4,0x12345,0x23456};
    CHECK(!avp_mp_hatch_consumed_cocoon(&c));
    AvpAmp *first=amp_req(),*second=amp_req();
    *first=(AvpAmp){.xpos=(s32)c.x,.ypos=(s32)c.y,.creature=AC_COCOON,.astype=18,.host_static=1,.animseq=AS_STAND};
    *second=*first;
    CHECK(!avp_mp_hatch_consumed_cocoon(&c));
    CHECK(first->creature==AC_COCOON && second->creature==AC_COCOON);
    second->xpos+=1;
    CHECK(avp_mp_hatch_consumed_cocoon(&c));
    CHECK(first->creature==AC_EGG && second->creature==AC_COCOON);
    CHECK(!avp_mp_hatch_consumed_cocoon(&c));
    CHECK(avp_mp_native_actor_leave(&scope,&actors[0]));
    CHECK(avp_mp_native_world_leave(&scope,&f->worlds[1]));
    puts("PASS: 68 cross-world cocoon respawns, 68 refused joins, 68 physical hatches, grid ownership, same-cell decoys, ambiguous/missing matches, same-world hatch and host restoration");
    return 0;
}
int main(void)
{
    static const s16 types[4]={PT_HUMAN,PT_ALIEN,PT_PREDATOR,PT_HUMAN};
    static uint8_t levelbytes[2][8+5*5*8],hostdoor[5*5*8],hostcollision[5*5*8];
    AvpMpRetailMap maps[2]={{0}};
    Fixture f={0};
    AvpMpNativeBackendHost host={0};
    AvpMpWorldBackend backend;
    AvpMpSession session={0};
    AvpMpInputConfig profiles;
    AvpMpCommandInput inputs={0};
    AvpMpPlayerCommand commands[AVP_LOCAL_MP_MAX_ACTORS]={{0}};
    AvpLocalMpSetup setup;
    AvpLocalMpOutputFrame output;
    AvpMpActorNativeState host_actor,after_actor;
    AvpMpDoorEngineState host_doors,after_doors;
    AvpMpAmpNativeState host_amp,after_amp;
    static uint32_t pixels[640u*456u];
    unsigned p,i,n;
    cur_level=9;maze_width=5;maze_height=5;frame_counter=789u;counttime=42;
    avp_doors_bind_maze(hostdoor,5,5);InitDoors();initialise();
    CHECK(avp_mp_doors_native_capture(&host_doors));
    CHECK(avp_mp_amp_native_capture(&host_amp));
    avp_collision_bind_maze(hostcollision,5,5);
    player_type=PT_HUMAN;player_energy=900;num_weps=4;
    cur_weps=0x1eu;cur_wepno=1;new_wepno=0;new_weapon();
    CHECK(avp_mp_actor_native_capture(&host_actor));
    for(p=0;p<4;p++){
        player_type=types[p];player_energy=(s16)(100+p*100);
        num_weps=types[p]==PT_HUMAN?4:types[p]==PT_ALIEN?3:6;
        cur_weps=0x7eu;cur_wepno=types[p]==PT_PREDATOR?4:1;
        new_wepno=0;new_weapon();
        CHECK(avp_mp_actor_native_capture(&f.actors[p]));
    }
    CHECK(avp_mp_actor_native_restore(&host_actor));
    for(i=0;i<2;i++){
        levelbytes[i][1]=5;levelbytes[i][3]=5;
        maps[i].bytes=levelbytes[i];maps[i].size=sizeof(levelbytes[i]);
        maps[i].width=5;maps[i].height=5;maps[i].level=3+i;maps[i].leases=1;
        f.worlds[i].map=&maps[i];
        f.worlds[i].pad_frame_counter=100u+i*100u;
        CHECK(avp_mp_hudworld_native_capture(&f.worlds[i].hud_world));
        f.worlds[i].hud_world.counttime=(s16)(150u+i*200u);
        CHECK(avp_mp_doors_world_init(&f.worlds[i].doors,
              levelbytes[i]+8,5,5,3+i));
        f.worlds[i].amp=host_amp;
        f.worlds[i].amp.free_count=AVP_NUM_AMPS;
        f.worlds[i].amp.host_amp_capacity=AVP_NUM_AMPS;
        for(n=0;n<AVP_NUM_AMPS;n++)
            f.worlds[i].amp.free_list[n]=(u16)(AVP_NUM_AMPS-1u-n);
    }
    avp_mp_input_defaults(&profiles);
    {
        AvpMpActorNativeState test_actor=f.actors[2];
        AvpMpPlayerCommand tuned={0};
        tuned.analog_enabled=1; /* same original PC gate as P1 */
        tuned.analog_axis_mask=4u;
        tuned.analog_turn=0.5f;
        tuned.analog_turn_sensitivity=3.0f;
        tuned.analog_turn_speed=2.5f;
        CHECK(avp_mp_native_input_prepare(&test_actor,&tuned,&profiles.player[2]));
        CHECK(test_actor.player.host_analog_aim);
        CHECK(test_actor.player.host_aim_turn==0.5f);
        CHECK(test_actor.player.host_aim_sensitivity==3.0f);
        CHECK(test_actor.player.host_aim_speed==2.5f);
        /* Disabling analog movement must disable analog stick yaw, even if
         * an axis remains assigned (P1 single-player parity). */
        tuned.analog_enabled=0;
        CHECK(avp_mp_native_input_prepare(&test_actor,&tuned,&profiles.player[2]));
        CHECK(!test_actor.player.host_analog_aim);
        CHECK(test_actor.player.host_aim_turn==0.0f);
        tuned.analog_enabled=1;
        /* Unlike S83, D-pad/button turning must receive the same tuning. */
        profiles.player[2].gamepad_turn_sensitivity=3.0f;
        profiles.player[2].gamepad_turn_speed=2.5f;
        tuned.analog_axis_mask=0u;
        tuned.analog_turn=0.0f;
        tuned.actions=(1u<<AVP_MP_TURN_RIGHT);
        tuned.digital_actions=tuned.actions;
        CHECK(avp_mp_native_input_prepare(&test_actor,&tuned,&profiles.player[2]));
        CHECK(test_actor.player.host_digital_turn_sensitivity==3.0f);
        CHECK(test_actor.player.host_digital_turn_speed==2.5f);
        profiles.player[2].gamepad_turn_speed=0.0f;
        CHECK(!avp_mp_native_input_prepare(&test_actor,&tuned,&profiles.player[2]));
        profiles.player[2].gamepad_turn_speed=2.5f;
        CHECK(test_actor.player.host_aim_turn==0.0f);
        CHECK(!test_actor.player.host_analog_motion);
    }
    profiles.player[1].key[AVP_MP_FORWARD]='j';
    inputs.keysyms[5]='j';
    CHECK(avp_mp_commands_take(&profiles,&inputs,4,commands));
    host.user=&f;host.profiles=&profiles;
    host.create_actor=spawn_actor;host.create_level=spawn_world;
    host.destroy_level=destroy_world;host.join_level=join_world;
    host.leave_level=leave_world;host.prepare_player1=prepare_p1;
    host.advance_actor=step_actor;
    host.snapshot_world_presentation=snapshot_dying_views;
    host.advance_level=step_world;host.draw_actor=draw_actor;
    CHECK(avp_mp_native_backend_valid(&host));
    backend=avp_mp_native_backend_ops();
    avp_local_mp_defaults(&setup);setup.enabled=1;setup.players=4;
    setup.species[0]=0;setup.species[1]=1;setup.species[2]=2;setup.species[3]=0;
    setup.level[0]=setup.level[1]=3;setup.level[2]=setup.level[3]=4;
    CHECK(avp_mp_session_start(&session,&setup,&backend,&host));
    CHECK(avp_mp_session_world_count(&session)==2);
    AvpMpWorldPresentationHistory expected[2]={0};
    for(unsigned k=0;k<2;k++){
        const AvpMpNativeWorld *w=session.worlds[k].context;
        avp_mp_world_presentation_capture(&expected[k],w->amp.actors,
            w->amp.slot_generation,w->map->bytes+8,w->map->width,w->map->height,
            w->map->level,1);
    }
    CHECK(avp_mp_session_tick(&session,commands));
    for(unsigned k=0;k<2;k++){
        const AvpMpNativeWorld *w=session.worlds[k].context;
        CHECK(avp_mp_world_presentation_matches(&w->presentation,w->map->level,
              w->map->width,w->map->height,session.tick));
        CHECK(memcmp(&w->presentation,&expected[k],sizeof expected[k])==0);
    }
    puts("PASS: two native worlds retain their own pre-tick AMP/door snapshots");
    CHECK(f.tick_actors[0]==1&&f.tick_actors[1]==1&&
          f.tick_actors[2]==1&&f.tick_actors[3]==1);
    CHECK(f.tick_levels[0]==1&&f.tick_levels[1]==1);
    CHECK(((AvpMpNativeWorld *)session.worlds[0].context)->pad_frame_counter==101u);
    CHECK(((AvpMpNativeWorld *)session.worlds[1].context)->pad_frame_counter==201u);
    CHECK(frame_counter==789u && counttime==42);
    CHECK(((AvpMpNativeWorld *)session.worlds[0].context)->hud_world.counttime==151);
    CHECK(((AvpMpNativeWorld *)session.worlds[1].context)->hud_world.counttime==351);
    for(p=0;p<4;p++){
        AvpMpActorNativeState *a=(AvpMpActorNativeState *)session.player[p];
        CHECK(a->player.player_energy==(s16)(102+p*100));
    }
    CHECK(((AvpMpNativeWorld *)session.worlds[0].context)->amp.inventory_table[2]==1);
    CHECK(((AvpMpNativeWorld *)session.worlds[1].context)->amp.inventory_table[2]==1);
    output.pixels=pixels;output.width=640;output.height=456;output.pitch=640;
    CHECK(avp_mp_session_compose(&session,&output,0)==4);
    CHECK(f.drawn_world==4);
    CHECK(pixels[0]==0x00001003u);
    CHECK(pixels[640u/2u]==0x00001103u);
    CHECK(pixels[640u*228u+0]==0x00001204u);
    CHECK(pixels[640u*456u-1]==0x0000a003u);
    CHECK(avp_mp_session_move(&session,1,4));
    CHECK(avp_mp_session_world_count(&session)==2);
    CHECK(avp_mp_session_player_world(&session,1)->level==4);
    CHECK(avp_mp_session_tick(&session,commands));
    CHECK(f.tick_levels[0]==2 && f.tick_levels[1]==2);
    CHECK(((AvpMpNativeWorld *)session.worlds[0].context)->pad_frame_counter==102u);
    CHECK(((AvpMpNativeWorld *)session.worlds[1].context)->pad_frame_counter==202u);
    CHECK(frame_counter==789u);
    CHECK(avp_mp_actor_native_capture(&after_actor));
    CHECK(memcmp(&host_actor,&after_actor,sizeof(host_actor))==0);
    CHECK(avp_mp_amp_native_capture(&after_amp));
    CHECK(memcmp(&host_amp,&after_amp,sizeof(host_amp))==0);
    CHECK(avp_mp_doors_native_capture(&after_doors));
    CHECK(memcmp(&host_doors,&after_doors,sizeof(host_doors))==0);
    CHECK(avp_collision_maze_data()==hostcollision && cur_level==9);
    /* S64: one original AMP update tick bound to the explicitly selected
     * ORIGINAL player context; enemy is ticked once, P1 is untouched. */
    CHECK(avp_mp_session_move(&session,1,3));
    {
        AvpMpNativeWorld *w=(AvpMpNativeWorld *)
            avp_mp_session_player_world(&session,1)->context;
        AvpMpNativeScope scope={0};
        AvpMpActorNativeState *roster[AVP_LOCAL_MP_MAX_ACTORS]={
            (AvpMpActorNativeState *)session.player[0],
            (AvpMpActorNativeState *)session.player[1],NULL,NULL};
        AvpMpActorNativeState *first=roster[0],*second=roster[1];
        s16 before0=first->player.player_energy,before1=second->player.player_energy;
        AvpMpAmpNativeState amp_before,amp_targeted;
        AvpMpActorNativeState actor_before,actor_targeted;
        CHECK(avp_mp_native_world_enter(&scope,w));
        AvpAmp *enemy=amp_req();
        CHECK(enemy!=NULL);
        enemy->mode=targeted_mode;enemy->host_static=0;
        enemy->timer=0;enemy->creature=AC_HUMAN;
        enemy->xpos=0x000a8000;enemy->ypos=0x000b8000;
        CHECK(avp_mp_native_world_leave(&scope,w));
        amp_before=w->amp;
        actor_before=*second;
        /* Bad roster rejected before any original timer/actor modification. */
        CHECK(!avp_mp_amp_step_targets(roster,8u,choose_second,NULL));
        CHECK(!avp_mp_amp_step_targets(roster,3u,choose_second,NULL));
        CHECK(memcmp(&amp_before,&w->amp,sizeof(amp_before))==0);
        /* A policy returning -1 means NO living target: an isolated dead
         * player may not fault the other worlds or redirect attacks to P1.
         * Truly invalid callback returns (-2) must still fail loudly. */
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets(roster,1u,choose_second,NULL));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(targeted_mode_visits==0u);
        w->amp=amp_before; /* restore snapshot for a separate error case */
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(!avp_mp_amp_step_targets(roster,1u,choose_invalid,NULL));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(targeted_mode_visits==0u);
        w->amp=amp_before;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets_spatial(roster,3u,choose_second,
             NULL,NULL,NULL,enemy_source_observer));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(targeted_mode_visits==1u);
        CHECK(enemy_source_begins==1u && enemy_source_ends==1u);
        CHECK(enemy_source_invalid==0u);
        CHECK(first->player.player_energy==before0);
        CHECK(second->player.player_energy==(s16)(before1-13));
        CHECK(w->amp.actors[2].timer==1u);
        amp_targeted=w->amp;
        actor_targeted=*second;
        /* Multiplayer world's original AMP snapshot must contain an actual
         * progressing PC video-beam sample, not the never-firing zero gate.
         * The selected victim and the original enemy update are unchanged. */
        CHECK(w->amp.beam_counter==avp_mp_amp_host_beam_value(w->pad_frame_counter));
        {
            unsigned even=0,odd=0;
            for(unsigned n=0;n<128;n++){
                if((avp_mp_amp_host_beam_value(n)&7u)==2u){
                    if(n&1u)odd++;else even++;
                }
            }
            /* Original Marines only evaluate combat every second AI tick.
             * The drifting phase must eventually reach both parities. */
            CHECK(even>0u && odd>0u);
        }
        /* Control experiment: reset the SAME world+actor, execute the
         * untouched original single-player UpdateAMPs once, compare every
         * original AMP/actor field. No replacement enemy physics or AI. */
        w->amp=amp_before;
        *second=actor_before;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_native_actor_enter(&scope,second));
        /* Match the single-player PC's pre-UpdateAMPs beam sample to the
         * world-local sample installed by the multiplayer dispatcher. */
        avp_amp_set_beam_counter(avp_mp_amp_host_beam_value(frame_counter));
        UpdateAMPs();
        CHECK(avp_mp_native_actor_leave(&scope,second));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(targeted_mode_visits==2u);
        CHECK(memcmp(&amp_targeted,&w->amp,sizeof(amp_targeted))==0);
        CHECK(memcmp(&actor_targeted,second,sizeof(actor_targeted))==0);
        CHECK(avp_mp_actor_native_capture(&after_actor));
        CHECK(memcmp(&host_actor,&after_actor,sizeof(host_actor))==0);
        /* Opt-in path through the REAL native session tick scheduler. */
        host.choose_amp_target=choose_second;
        CHECK(avp_mp_session_tick(&session,commands));
        CHECK(targeted_mode_visits==3u);
        CHECK(first->player.player_energy==(s16)(before0+2));
        CHECK(second->player.player_energy==(s16)(before1-24));
        CHECK(w->amp.actors[2].timer==2u);
        /* Original-frame order: actor updates -> one original AMP/world
         * update -> one isolated weapon/HUD post pass for each participant. */
        host.advance_actor_post_world=step_post_actor;
        CHECK(avp_mp_session_tick(&session,commands));
        for(unsigned k=0;k<4u;k++){
            const AvpMpActiveWorld *actor_world=avp_mp_session_player_world(&session,k);
            CHECK(f.post_actors[k]==1u);
            CHECK(actor_world!=NULL);
            CHECK(f.post_observed_world[k]==f.tick_levels[actor_world->level-3u]);
            CHECK(((AvpMpActorNativeState *)session.player[k])->weapon.ammo_info[0].cur==
                  (u16)(f.actors[k].weapon.ammo_info[0].cur+1u));
        }
        CHECK(avp_mp_actor_native_capture(&after_actor));
        CHECK(memcmp(&host_actor,&after_actor,sizeof(host_actor))==0);
    }
    /* RE27/S78: the player's world can be empty of LIVING players during
     * their independent death fade. Other worlds must continue ticking.
     * This is a real native multiworld AMP session, not a stub callback. */
    CHECK(avp_mp_session_move(&session,1,4));
    CHECK(avp_mp_session_player_world(&session,0)->level==3);
    CHECK(avp_mp_session_player_world(&session,1)->level==4);
    {unsigned before_visits=targeted_mode_visits;
     unsigned before_w0=f.tick_levels[0],before_w1=f.tick_levels[1];
     AvpMpActorNativeState *victim=(AvpMpActorNativeState *)session.player[0];
     AvpMpActorNativeState *survivor=(AvpMpActorNativeState *)session.player[1];
     s16 before_survivor=survivor->player.player_energy;
     victim->player.player_energy=-100;  /* still dead after test actor tick */
     f.dying_mask=1u; /* P1 is visually dying; skip original input in production */
     host.choose_amp_target=choose_living;
     CHECK(avp_mp_session_tick(&session,commands));
     CHECK(!session.faulted);
     CHECK(f.tick_levels[0]==before_w0+1u && f.tick_levels[1]==before_w1+1u);
     CHECK(targeted_mode_visits==before_visits); /* no attack on dead P1 */
     CHECK(survivor->player.player_energy==(s16)(before_survivor+5));
     CHECK(avp_mp_session_player_world(&session,0)->level==3);
     CHECK(avp_mp_session_player_world(&session,1)->level==4);
     CHECK(f.death_view_snapshots[0]==1u);
     CHECK(f.death_view_snapshots[1]==0u);
     CHECK(f.snapshot_pre_update_ok>=2u);
     /* A second death-fade tick must refresh the view AGAIN, even though
      * the dead player's actor state has not advanced at all. */
     CHECK(avp_mp_session_tick(&session,commands));
     CHECK(f.death_view_snapshots[0]==2u);
     CHECK(!session.faulted);
    }
    /* S88: one Alien corpse acid hazard must touch EVERY living player
     * within the original rectangular range, not just the player selected
     * by the enemy's target-lock/LOS policy. Exercise the exact original
     * AMP mode and original PLAYER.S actor scopes in one native world. */
    CHECK(avp_mp_session_move(&session,1,3));
    CHECK(avp_mp_session_move(&session,2,3));
    CHECK(avp_mp_session_move(&session,3,3));
    {
        AvpMpNativeWorld *w=(AvpMpNativeWorld *)
            avp_mp_session_player_world(&session,0)->context;
        AvpMpActorNativeState *roster[AVP_LOCAL_MP_MAX_ACTORS]={0};
        AvpMpNativeScope scope={0};
        s16 previous[4];
        unsigned sfx_before;
        for(unsigned n=0;n<4;n++){
            roster[n]=(AvpMpActorNativeState *)session.player[n];
            CHECK(roster[n]!=NULL);
            roster[n]->player.player_energy=(s16)(200+n*100);
            roster[n]->player.game_over=0;
            roster[n]->player.x_pos=0x000a8000u;
            roster[n]->player.y_pos=0x000b8000u;
        }
        roster[2]->player.x_pos=0x000c8000u;
        roster[3]->player.y_pos=0x000d8000u;
        for(unsigned n=0;n<4;n++)previous[n]=roster[n]->player.player_energy;
        CHECK(avp_mp_native_world_enter(&scope,w));
        {
            AvpAmp *acid=&amp_data[2];
            acid->mode=avp_amp_builtin_mode_for_def(52u);
            acid->astype=52;
            acid->host_static=0;
            acid->creature=AC_ALIEN;
            acid->xpos=0x000a8000;
            acid->ypos=0x000b8000;
            acid->flags=0;
            CHECK(acid->mode!=NULL);
            CHECK(avp_amp_is_acid_puddle(acid));
            acid->host_static=1u;
            CHECK(!avp_amp_is_acid_puddle(acid));
            acid->host_static=0u;
        }
        CHECK(avp_mp_native_world_leave(&scope,w));
        /* Single-player original AMP acid mode, scoped to the Alien
           player, must also leave their health and sound state intact. */
        CHECK(avp_mp_native_world_enter(&scope,w));
        {
            AvpMpActorNativeScope alien_scope={0};
            CHECK(avp_mp_actor_scope_enter(&alien_scope,roster[1]));
            {s16 before=player_energy;
             AvpAmp *acid=&amp_data[2];
             CHECK(acid->mode!=NULL);
             acid->mode(acid);
             CHECK(player_energy==before);
             CHECK((acid->flags&(1u<<AMP_ALTFRAME))==0u);
            }
            CHECK(avp_mp_actor_scope_leave(&alien_scope,roster[1]));
        }
        CHECK(avp_mp_native_world_leave(&scope,w));
        sfx_before=acid_sound_events;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets(roster,15u,choose_second,NULL));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(roster[0]->player.player_energy==previous[0]-3);
        /* An Alien player standing directly in the puddle is immune. */
        CHECK(roster[1]->player.player_energy==previous[1]);
        CHECK(roster[2]->player.player_energy==previous[2]);
        CHECK(roster[3]->player.player_energy==previous[3]);
        CHECK(acid_sound_events==sfx_before+1u);
        CHECK((w->amp.actors[2].flags&(1u<<AMP_ALTFRAME))!=0u);
        /* P0 moves off; P1 remains on. Audio doesn't restart and P1
         * continues taking exactly one contact tick, not two. */
        roster[0]->player.x_pos=0x000c8000u;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets(roster,15u,choose_living,NULL));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(roster[0]->player.player_energy==previous[0]-3);
        CHECK(roster[1]->player.player_energy==previous[1]);
        CHECK(acid_sound_events==sfx_before+1u);
        CHECK((w->amp.actors[2].flags&(1u<<AMP_ALTFRAME))==0u);
        /* Nobody in contact: stop flag, then a completely different
         * player may enter and take damage without enemy retargeting. */
        roster[1]->player.x_pos=0x000c8000u;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets(roster,15u,choose_second,NULL));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK((w->amp.actors[2].flags&(1u<<AMP_ALTFRAME))==0u);
        roster[2]->player.x_pos=0x000a8000u;
        roster[3]->player.y_pos=0x000b8000u;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets(roster,15u,choose_second,NULL));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(roster[2]->player.player_energy==previous[2]-3);
        CHECK(roster[3]->player.player_energy==previous[3]-3);
        CHECK(acid_sound_events==sfx_before+2u);
        /* A dead player never receives acid while their co-op death fade
         * runs; the other living person sharing the puddle still does. */
        roster[3]->player.player_energy=0;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets(roster,15u,choose_living,NULL));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(roster[2]->player.player_energy==previous[2]-6);
        CHECK(roster[3]->player.player_energy==0);
        /* Different-level player may not be damaged by this puddle. */
        CHECK(avp_mp_session_move(&session,2,4));
        {
            s16 away=roster[2]->player.player_energy;
            CHECK(avp_mp_native_world_enter(&scope,w));
            CHECK(avp_mp_amp_step_targets(roster,11u,choose_living,NULL));
            CHECK(avp_mp_native_world_leave(&scope,w));
            CHECK(roster[2]->player.player_energy==away);
        }
        /* All remaining same-world participants are dead: an abandoned
         * puddle still updates its own contact state without a target. */
        roster[0]->player.player_energy=0;
        roster[1]->player.player_energy=0;
        sfx_before=acid_sound_events;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets(roster,11u,choose_living,NULL));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK((w->amp.actors[2].flags&(1u<<AMP_ALTFRAME))==0u);
        CHECK(acid_sound_events==sfx_before);
        /* R126: local multiplayer footsteps MUST be attributed to each
         * contacting actor, rather than playing one global ACIDX whenever
         * any actor touches the same puddle. Restore two living Marines
         * on the same acid contact square and bind the true level scope. */
        roster[0]->player.player_energy=200;
        roster[3]->player.player_energy=200;
        roster[0]->player.game_over=0;
        roster[3]->player.game_over=0;
        roster[0]->player.x_pos=roster[3]->player.x_pos=0x000a8000u;
        roster[0]->player.y_pos=roster[3]->player.y_pos=0x000b8000u;
        memset(w->acid_contact_masks,0,sizeof w->acid_contact_masks);
        private_acid_events=0u;
        memset(private_acid_by_player,0,sizeof private_acid_by_player);
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets_local_acid(roster,9u,choose_living,NULL,
                  w->acid_contact_masks,private_acid_observer));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(private_acid_events==2u);
        CHECK(private_acid_by_player[0]==1u && private_acid_by_player[3]==1u);
        CHECK(acid_sound_events==sfx_before); /* NO shared global sound */
        CHECK(w->acid_contact_masks[2]==9u);
        CHECK(roster[0]->player.player_energy==197);
        CHECK(roster[3]->player.player_energy==197);
        /* Standing in acid keeps hurting, but does not replay the sound. */
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets_local_acid(roster,9u,choose_living,NULL,
                  w->acid_contact_masks,private_acid_observer));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(private_acid_events==2u);
        CHECK(roster[0]->player.player_energy==194);
        CHECK(roster[3]->player.player_energy==194);
        /* One person leaves and returns while the other still stands on
         * acid: the returning person receives their own fresh footstep,
         * even though the original puddle's shared ALTFRAME stays set. */
        roster[0]->player.x_pos=0x000c8000u;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets_local_acid(roster,9u,choose_living,NULL,
                  w->acid_contact_masks,private_acid_observer));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(w->acid_contact_masks[2]==8u && private_acid_events==2u);
        roster[0]->player.x_pos=0x000a8000u;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets_local_acid(roster,9u,choose_living,NULL,
                  w->acid_contact_masks,private_acid_observer));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(private_acid_events==3u && private_acid_by_player[0]==2u);
        CHECK(private_acid_by_player[3]==1u);
        /* Immune and dead actors get neither contact damage nor a cue. */
        roster[0]->player.player_energy=0;
        CHECK(avp_mp_native_world_enter(&scope,w));
        CHECK(avp_mp_amp_step_targets_local_acid(roster,11u,choose_living,NULL,
                  w->acid_contact_masks,private_acid_observer));
        CHECK(avp_mp_native_world_leave(&scope,w));
        CHECK(private_acid_events==3u);
        CHECK(private_acid_by_player[1]==0u); /* Alien is immune */
        CHECK(private_acid_by_player[2]==0u); /* another level */
        /* High slots must not alias any of the low 64 contact bits. */
        {
            AvpMpActorNativeState high[2]={*roster[3],*roster[3]};
            AvpMpActorNativeState *wide[AVP_LOCAL_MP_MAX_ACTORS]={0};
            const AvpMpActorMask mask=AVP_MP_ACTOR_BIT(64u)|AVP_MP_ACTOR_BIT(67u);
            wide[64]=&high[0];wide[67]=&high[1];
            high[0].player.player_energy=high[1].player.player_energy=200;
            CHECK(avp_mp_native_world_enter(&scope,w));
            CHECK(avp_mp_amp_step_targets_local_acid(wide,mask,choose_living,NULL,
                      w->acid_contact_masks,private_acid_observer));
            CHECK(avp_mp_native_world_leave(&scope,w));
            CHECK(w->acid_contact_masks[2]==mask);
            CHECK(private_acid_by_player[64]==1u && private_acid_by_player[67]==1u);
            CHECK(high[0].player.player_energy==197 && high[1].player.player_energy==197);
            CHECK(avp_mp_native_world_enter(&scope,w));
            CHECK(avp_mp_amp_step_targets_local_acid(wide,mask,choose_living,NULL,
                      w->acid_contact_masks,private_acid_observer));
            CHECK(avp_mp_native_world_leave(&scope,w));
            CHECK(private_acid_by_player[64]==1u && private_acid_by_player[67]==1u);
            CHECK(high[0].player.player_energy==194 && high[1].player.player_energy==194);
        }
        CHECK(avp_mp_actor_native_capture(&after_actor));
        CHECK(memcmp(&host_actor,&after_actor,sizeof(host_actor))==0);
    }
    /* R272: a duct passenger is not in this level for collision, targeting,
     * death-spray or acid contact from fade-out through the LAST fade-in
     * field. Other actors and the authentic AMP/world tick continue. */
    {
        AvpMpActorNativeState *passenger=(AvpMpActorNativeState *)session.player[3];
        AvpMpLife transit={0};
        s16 before;
        unsigned acid_before,visits_before,world_before;
        CHECK(passenger!=NULL);
        passenger->player.player_energy=200;
        passenger->player.x_pos=0x000a8000u;
        passenger->player.y_pos=0x000b8000u;
        host.actor_world_present=actor_world_present;
        avp_mp_life_begin(&transit);
        f.vent_mask=1u<<3;
        before=passenger->player.player_energy;
        acid_before=private_acid_events;
        visits_before=targeted_mode_visits;
        world_before=f.tick_levels[0];
        CHECK(avp_mp_session_tick(&session,commands));
        CHECK(passenger->player.player_energy==before);
        CHECK(private_acid_events==acid_before);
        CHECK(f.tick_levels[0]==world_before+1u);
        CHECK(targeted_mode_visits>=visits_before);
        for(unsigned i=0;i<64u;i++)(void)avp_mp_life_display_step(&transit);
        CHECK(transit.phase==AVP_MP_LIFE_WAIT_LEVEL);
        avp_mp_life_resumed(&transit);
        CHECK(transit.phase==AVP_MP_LIFE_FADE_IN);
        for(unsigned i=0;i<63u;i++)(void)avp_mp_life_display_step(&transit);
        CHECK(avp_mp_life_busy(&transit));
        CHECK(avp_mp_session_tick(&session,commands));
        CHECK(passenger->player.player_energy==before);
        CHECK(private_acid_events==acid_before);
        CHECK(!avp_mp_life_display_step(&transit));
        CHECK(!avp_mp_life_busy(&transit));
        f.vent_mask=0u;
        CHECK(avp_mp_session_tick(&session,commands));
        CHECK(passenger->player.player_energy<before+5);
        /* On re-entry the normal world step resumes; a cue is not
         * guaranteed if this original puddle has already aged out. */
        CHECK(passenger->player.player_energy!=before);
        CHECK(f.vent_mask==0u);
    }
    {
        AvpMpActorNativeState *victim=session.player[0],*other=session.player[3];
        AvpMpNativeWorld *w=avp_mp_session_player_world(&session,0)->context;
        AvpMpNativeScope scope={0};
        CHECK(victim && other && w);
        victim->player.player_energy=200;victim->player.game_over=0;
        other->player.player_energy=200;other->player.game_over=0;
        victim->player.x_pos=other->player.x_pos=0x000a8000u;
        victim->player.y_pos=other->player.y_pos=0x000b8000u;
        CHECK(avp_mp_native_world_enter(&scope,w));
        amp_data[1].host_static=0; amp_data[1].mode=targeted_mode;
        amp_data[2].mode=avp_amp_builtin_mode_for_def(52u);
        amp_data[2].astype=52; amp_data[2].host_static=0;
        amp_data[2].creature=AC_ALIEN; amp_data[2].xpos=0x000a8000;
        amp_data[2].ypos=0x000b8000; amp_data[2].flags=0;
        CHECK(avp_mp_native_world_leave(&scope,w));
        memset(w->acid_contact_masks,0,sizeof w->acid_contact_masks);
        host.on_acid_contact=private_acid_observer;
        avp_mp_life_wait(&f.respawn_life[0]);avp_mp_life_resumed(&f.respawn_life[0]);
        unsigned visits=targeted_mode_visits;
        CHECK(avp_mp_session_tick(&session,commands));
        CHECK(victim->player.player_energy==200);
        CHECK(targeted_mode_visits>visits);
        CHECK(!(w->acid_contact_masks[2]&AVP_MP_ACTOR_BIT(0)));
        for(unsigned i=0;i<63;i++)avp_mp_life_display_step(&f.respawn_life[0]);
        CHECK(avp_mp_session_tick(&session,commands));
        CHECK(victim->player.player_energy==200);
        CHECK(!(w->acid_contact_masks[2]&AVP_MP_ACTOR_BIT(0)));
        avp_mp_life_display_step(&f.respawn_life[0]);
        CHECK(avp_mp_session_tick(&session,commands));
        CHECK(victim->player.player_energy<200);
        CHECK(w->acid_contact_masks[2]&AVP_MP_ACTOR_BIT(0));
        puts("PASS: respawning positive-health actor excluded from enemy and acid visitor until final fade field");
    }
    avp_mp_session_stop(&session);
    CHECK(check_cross_world_cocoon(&f)==0);
    CHECK(check_owned_cocoons(&f)==0);
    CHECK(check_cocoon_credit(&f)==0);
    CHECK(check_enemy_score_credit(&f)==0);
    CHECK(check_egg_score_credit(&f)==0);
    CHECK(check_delayed_score(&f)==0);
    CHECK(check_barrel_chain_score(&f)==0);
    puts("PASS: native multiworld session, Alien player acid immunity, other species acid contact, death isolation, source AMP parity and host restoration");
    return 0;
}
