/* Actual original MAZESCRN.S weapon command-stream state and Predator unlock
 * isolation. Only unrelated audio/projectile/math engine dependencies mocked.
 */
#include "local_mp_weapon_native.h"
#include "local_mp_input.h"
#include "local_mp_bot.h"
#include "amp.h"
#include "local_mp_sprite_pose.h"
#include "player.h"
#include "joypad.h"
#include "maze.h"
#include "music.h"
#include "avp_runtime.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); return 1; } } while(0)

/* Only external state used by selected original script entrypoints. */
s16 player_type,player_energy,cheat;
s32 score;
u16 player_vel;
s16 alien_bite;
u8 wep_fire;
s16 medpak;
u16 invisflag;
AvpAmmoInfo ammo_info[6];
volatile u32 joy_edge;
s32 sin_ang,cos_ang;
uintptr_t savegame;

/* Stand-ins for audio/render/projectile services only, not game logic. */
s32 cos_d0(u16 angle) { (void)angle; return 0; }
static unsigned projectile_count,hit_count;
AvpAmp *player_weapon(s32 a,s32 b,u16 c,u16 d,s32 e,s32 f)
{ (void)a;(void)b;(void)c;(void)d;(void)e;(void)f; ++projectile_count;return NULL; }
u32 avp_music_placed_voice(unsigned descriptor,unsigned voice)
{ (void)descriptor;(void)voice; return 0xAABB; }
u32 TFX(unsigned id) { (void)id; return 0; }
static u32 last_killed_weapon_sound;
void StopLoop(u32 id) { (void)id; }
void KillSfx(u32 id) { last_killed_weapon_sound=id; }
AvpAmp *TestSpark(void) { return NULL; }
static AvpAmp *shot_stub(s16 damage,u32 distance,u16 width)
{ (void)damage;(void)distance;(void)width; ++hit_count;return NULL; }

static int equal(const AvpMpWeaponEngineState *a,
                 const AvpMpWeaponEngineState *b)
{
    return memcmp(a,b,sizeof(*a))==0;
}

/* R589: exercise the actual nine-press sequence, then verify the recovery
 * frame and subsequent idle ticks. The private native state bridge exposes
 * the production script pointer rather than relying on a screenshot. */
static int facehug_recovery_r589(void)
{
    unsigned cases=0;
    static const s16 species[]={PT_HUMAN,PT_PREDATOR};
    for(unsigned s=0;s<2;s++)for(int fast=0;fast<2;fast++)
    for(s16 weapon=0;weapon<=(s?6:4);weapon++)
    for(unsigned interrupted=0;interrupted<(weapon?3u:1u);interrupted++){
        AvpMpWeaponEngineState idle,attached,after;
        AvpFirstPersonOverlayState pose;
        player_type=species[s];num_weps=s?6:4;cur_weps=0x7eu;
        cur_wepno=weapon;new_wepno=0;wep_fire=0;player_vel=0;
        hugkill=hug_recov=hug_throw=unstick_dir=0;
        joy_edge=0xffffffffu;player_energy=3000;
        avp_mazescrn_mp_fast_equip(fast);
        for(int i=0;i<6;i++)ammo_info[i].cur=100;
        new_weapon();
        /* Reset the authored pose and capture it as the oracle. */
        if(weapon)frame0();
        CHECK(avp_mp_weapon_native_capture(&idle));
        attached=idle;attached.wep_animptr=NULL;attached.mp_equip_phase=0;
        attached.wep_desel=0;attached.wait_state=0;attached.fire_damage=0;
        attached.a1st_time=1;
        if(interrupted==1){
            attached.wep_animptr=idle.cur_def->move_in;attached.mp_equip_phase=1;
            attached.wep_x=50*65536;attached.wep_y=60*65536;
        }else if(interrupted==2){
            attached.wep_animptr=idle.cur_def->actions[0];attached.wait_state=0xff;
            attached.wait_ptr=idle.cur_def->actions[0];
            attached.wep_xvel=65536;attached.wep_yvel=-65536;
        }
        CHECK(avp_mp_weapon_native_restore(&attached));
        hugkill=1;wep_fire=0xff;
        update_wep();CHECK(hug_throw==9 && !hug_recov);
        for(unsigned press=0;press<9;press++){
            joy_edge=~(1u<<JOY_LEFT);update_wep();
            CHECK(hug_throw==8-(s16)press && hugkill);
            if(press!=8){joy_edge=0xffffffffu;update_wep();CHECK(!hug_recov);}
        }
        CHECK(hug_recov && player_energy==2820);
        joy_edge=0xffffffffu;update_wep();
        CHECK(avp_mp_weapon_native_capture(&after));
        CHECK(!after.hugkill && !after.hug_recov && !after.hug_throw);
        CHECK(!after.wep_animptr && !after.mp_equip_phase && !after.wait_state && !wep_fire);
        CHECK(after.cur_wepno==weapon && after.cur_def==idle.cur_def && player_energy==2820);
        CHECK(!memcmp(after.ammo_info,idle.ammo_info,sizeof idle.ammo_info));
        for(unsigned tick=0;tick<16;tick++){
            avp_mazescrn_get_overlay_state(&pose);
            CHECK(!pose.intro_preview);
            CHECK(avp_mp_weapon_native_capture(&after));
            CHECK(!after.wep_animptr && !after.mp_equip_phase);
            CHECK(!pose.use1_visible && !pose.use2_visible);
            if(weapon){
                CHECK(pose.overlay_visible==idle.over_visible);
                if(pose.overlay_visible)CHECK(pose.overlay_id==idle.over_id);
                CHECK(pose.x==idle.wep_x && pose.y==idle.wep_y);
                CHECK(!after.wep_xvel && !after.wep_yvel);
            }else CHECK(!pose.overlay_visible);
            update_wep();
        }
        if(weapon){
            wep_fire=1;update_wep();CHECK(avp_mp_weapon_native_capture(&after));
            CHECK(after.wep_animptr && !after.mp_equip_phase);
        }
        ++cases;
    }
    avp_mazescrn_mp_fast_equip(0);wep_fire=0;
    printf("PASS R589: %u complete facehugger recoveries, resting poses, no redraw, immediate attack, unarmed and fast-equip modes\n",cases);
    return 0;
}

/* R674: bot decisions drive the actual native weapon interpreter. The
 * active-low A/B/C selection rule is the one in PLAYER.S/PlayerWeapons;
 * use native UpdtScrOverlays, not a synthetic equip timer. The hit callback
 * supplies a test Marine and records actual FIRE events. */
static AvpAmp melee_target;
static unsigned melee_fired[4],melee_order[128],melee_count;
static AvpAmp *melee_shot(s16 damage,u32 distance,u16 width){
    if(damage>0 && distance==0x9000u && width==20 && cur_wepno>=1 && cur_wepno<=3){
        melee_fired[cur_wepno]++;
        if(melee_count<128)melee_order[melee_count++]=(unsigned)cur_wepno;
        return &melee_target;
    }
    return NULL;
}
static int alien_bot_native_r674(void){
    unsigned cases=0;
    for(unsigned coop=0;coop<2;coop++)for(unsigned behavior=0;behavior<3;behavior++)
    for(unsigned slot=0;slot<68;slot+=slot==0?32:35)for(unsigned wide=0;wide<2;wide++){
        AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpWeaponEngineState a;
        memset(&melee_target,0,sizeof melee_target);memset(melee_fired,0,sizeof melee_fired);melee_count=0;
        player_type=PT_ALIEN;player_energy=1000;player_vel=0;hugkill=hug_recov=0;
        InitWeps();cur_weps=0x0e;cur_wepno=2;new_wepno=0;wep_fire=0;new_weapon();
        for(unsigned t=0;t<20;t++)update_wep();
        avp_mazescrn_set_shot_callback(melee_shot);
        v.player_species=AVP_MP_ALIEN;v.behavior=behavior;v.player_index=slot;
        v.player_energy=v.max_energy=1000;v.observed_world_level=2;v.deathmatch=!coop;
        v.goal=coop?AVP_MP_BOT_COCOON:AVP_MP_BOT_HOSTILE;
        v.has_target=v.hostile_target=v.target_visible=v.target_energy_positive=v.target_is_marine=1;
        v.target_slot=1;v.x=v.y=10*65536+32768;v.target_y=v.y;
        v.alien_weapon_valid=1;v.heading=0;
        unsigned interrupted=0,last_selected=0;
        for(unsigned t=1;t<=120;t++){
            CHECK(avp_mp_weapon_native_capture(&a));v.tick=t;
            v.current_weapon=(unsigned)a.cur_wepno;v.alien_weapon_busy=a.wep_animptr!=NULL;
            v.alien_weapon_equipping=a.wep_desel||a.mp_equip_phase;
            for(unsigned i=0;i<3;i++)v.alien_charge[i]=a.ammo_info[i].cur;
            v.target_is_stunned=!!(melee_target.flags&(1u<<AMP_STUN));
            /* A brief one-tick miss in the middle of a non-claw draw must
             * not select claw again. The target returns to melee range. */
            const unsigned slip=v.alien_weapon_equipping && (t%3u==0u) && (last_selected==1u || last_selected==3u);
            v.target_x=v.x+(slip?(wide?0x1a000u:0xc000u):0x7300u);
            AvpMpPlayerCommand c;avp_mp_bot_step_precise(&s,&v,0,&c);
            const unsigned b=c.digital_actions;
            unsigned selected=(b&(1u<<AVP_MP_ALIEN_TAIL))?1u:(b&(1u<<AVP_MP_ALIEN_BITE))?3u:(b&(1u<<AVP_MP_ALIEN_CLAW))?2u:0u;
            CHECK(!(b&(1u<<AVP_MP_FIRE)));
            if(slip){CHECK(selected==last_selected);interrupted++;}
            last_selected=selected;
            new_wepno=(s16)(selected?selected:2u);wep_fire=selected?0xff:0;
            UpdtScrOverlays();
        }
        printf("R676 native alien coop=%u behavior=%u slot=%u wide=%u claw=%u tail=%u bite=%u draw_slips=%u\n",coop,behavior,slot,wide,melee_fired[2],melee_fired[1],melee_fired[3],interrupted);
        CHECK(melee_fired[2]>=1 && interrupted>0);
        if(coop){CHECK(melee_fired[1]==1 && melee_fired[3]==0 && melee_fired[2]>=2 && melee_count>=3);CHECK(melee_order[0]==2 && melee_order[1]==1 && melee_order[2]==2);}
        else CHECK(melee_fired[3]>=3);
        cases++;
    }
    avp_mazescrn_set_shot_callback(shot_stub);wep_fire=0;
    printf("PASS R676: %u native Alien attack-script cases\n",cases);
    return 0;
}

int main(void)
{
    AvpMpWeaponEngineState host,after,players[4],bad;
    AvpMpWeaponScope scope={0},nested={0};
    AvpFirstPersonOverlayState over;
    static const s16 species[]={PT_HUMAN,PT_ALIEN,PT_PREDATOR,PT_HUMAN};
    static const s16 weapons[]={1,2,4,3};

    /* R20 Enhancement: Marine firearm rays reach the authored map wall;
     * original range must be restored when toggled off. Projectiles and
     * both species' melee remain unchanged. */
    player_type=PT_HUMAN;cur_wepno=1;new_weapon();
    avp_mazescrn_set_unlimited_shooting_range(0);fire_wep();
    CHECK(fire_distance==0x88000u);
    avp_mazescrn_set_unlimited_shooting_range(1);fire_wep();
    CHECK(fire_distance==0x7fff00u);
    cur_wepno=2;new_weapon();fire_wep();
    CHECK(fire_distance==0x7fff00u);
    cur_wepno=4;new_weapon();fire_wep();
    CHECK(fire_distance==0x7fff00u);
    cur_wepno=3;new_weapon();fire_wep();
    CHECK(fire_distance==0u);
    player_type=PT_ALIEN;cur_wepno=3;new_weapon();fire_wep();
    CHECK(fire_distance==0x9000u);
    player_type=PT_PREDATOR;cur_wepno=4;new_weapon();fire_wep();
    CHECK(fire_distance==0x9000u);
    avp_mazescrn_set_unlimited_shooting_range(0);
    player_type=PT_HUMAN;cur_wepno=1;new_weapon();fire_wep();
    CHECK(fire_distance==0x88000u);

    player_type=PT_HUMAN;
    cur_wepno=1;
    cur_weps=0x1eu;
    num_weps=4;
    new_weapon();
    ammo_info[0].cur=22;
    CHECK(avp_mp_weapon_native_capture(&host));
    CHECK(host.cur_def==avp_weapon_def(PT_HUMAN,1));

    for (unsigned i=0;i<4u;i++) {
        player_type=species[i];
        cur_wepno=weapons[i];
        cur_weps=0x7eu;
        num_weps=species[i]==PT_HUMAN?4:species[i]==PT_ALIEN?3:6;
        new_weapon();
        ammo_info[0].cur=(u16)(30+i);
        medpak=(s16)(100+i);
        CHECK(avp_mp_weapons_native_set_index(i%4u));
        CHECK(avp_mp_weapon_native_capture(&players[i]));
    }
    CHECK(avp_mp_weapon_native_restore(&host));
    player_type=PT_HUMAN;

    /* Tick original weapon scripts in four independent slots without changing
     * any other slot. This is *not* a full player/world gameplay tick. */
    for (unsigned i=0;i<4u;i++) {
        player_type=species[i];
        CHECK(avp_mp_weapon_scope_enter(&scope,&players[i]));
        CHECK(!avp_mp_weapon_scope_enter(&nested,&players[(i+1u)%4u]));
        CHECK(cur_wepno==weapons[i]);
        CHECK(ammo_info[0].cur==(u16)(30+i));
        CHECK(medpak==(s16)(100+i));
        CHECK(avp_mp_weapons_native_get_index()==i%4u);
        avp_mazescrn_get_overlay_state(&over);
        CHECK(over.overlay_id>=0);
        update_wep();
        ++ammo_info[0].cur;
        CHECK(avp_mp_weapon_scope_leave(&scope,&players[i]));
        CHECK(!avp_mp_weapon_scope_leave(&scope,&players[i]));
        player_type=PT_HUMAN;
        CHECK(avp_mp_weapon_native_capture(&after));
        CHECK(equal(&host,&after));
    }
    for (unsigned i=0;i<4u;i++) {
        CHECK(players[i].ammo_info[0].cur==(u16)(31+i));
        player_type=species[i];
        CHECK(avp_mp_weapon_scope_enter(&scope,&players[i]));
        CHECK(cur_wepno==weapons[i]);
        CHECK(ammo_info[0].cur==(u16)(31+i));
        CHECK(avp_mp_weapon_scope_leave(&scope,&players[i]));
    }
    player_type=PT_HUMAN;
    CHECK(avp_mp_weapon_native_capture(&after));
    CHECK(equal(&host,&after));

    /* RE31 R17: the F2 runtime must apply the live F12 Unlimited Shooting
     * Range toggle before EACH scoped actor's weapon-script tick. The single-
     * player pc_main settings loop is bypassed by the F2 dispatch. Exercise
     * the real original fire_wep() in separately restored actor weapon states.
     * Only Marine hitscan slots 1/2/4 extend; others retain source ranges. */
    for(unsigned i=0;i<4u;i++){
        const AvpWeaponDef *def=avp_weapon_def(species[i],weapons[i]);
        u32 retail;
        CHECK(def!=NULL);
        retail=(u32)def->distance<<8;
        player_type=species[i];
        CHECK(avp_mp_weapon_scope_enter(&scope,&players[i]));
        avp_mazescrn_set_unlimited_shooting_range(1);
        fire_wep();
        CHECK(fire_distance==((species[i]==PT_HUMAN &&
                              (weapons[i]==1||weapons[i]==2||weapons[i]==4))?
                              0x7fff00u:retail));
        avp_mazescrn_set_unlimited_shooting_range(0);
        fire_wep();
        CHECK(fire_distance==retail);
        CHECK(avp_mp_weapon_scope_leave(&scope,&players[i]));
    }
    /* Two different Marine actors may use the same global toggle and must
     * not inherit the prior actor's saved fire_distance or weapon selection. */
    for(unsigned i=0;i<2u;i++){
        unsigned slot=i?3u:0u; /* P4 and P1 */
        player_type=PT_HUMAN;
        CHECK(avp_mp_weapon_scope_enter(&scope,&players[slot]));
        for(s16 w=1;w<=4;w++){
            const AvpWeaponDef *def=avp_weapon_def(PT_HUMAN,w);
            cur_wepno=w;
            new_weapon();
            avp_mazescrn_set_unlimited_shooting_range(1);
            fire_wep();
            CHECK(fire_distance==((w==1||w==2||w==4)?
                                  0x7fff00u:((u32)def->distance<<8)));
            avp_mazescrn_set_unlimited_shooting_range(0);
            fire_wep();
            CHECK(fire_distance==((u32)def->distance<<8));
        }
        CHECK(avp_mp_weapon_scope_leave(&scope,&players[slot]));
    }
    avp_mazescrn_set_unlimited_shooting_range(0);
    player_type=PT_HUMAN;
    CHECK(avp_mp_weapon_native_capture(&after));
    CHECK(equal(&host,&after));

    /* S74: the original PC next/previous weapon request must execute while
     * THAT player's MAZESCRN state is bound. Verify real original cycle
     * selection, not a replacement host-side weapon switch implementation. */
    {
        s16 other=players[1].new_wepno;
        CHECK(avp_mp_weapon_scope_enter(&scope,&players[0]));
        new_wepno=1;
        avp_weapons_cycle(1,4);
        CHECK(new_wepno==2);
        CHECK(avp_mp_weapon_scope_leave(&scope,&players[0]));
        CHECK(players[0].new_wepno==2);
        CHECK(players[1].new_wepno==other);
        CHECK(avp_mp_weapon_scope_enter(&scope,&players[3]));
        new_wepno=3;
        avp_weapons_cycle(-1,4);
        CHECK(new_wepno==2);
        CHECK(avp_mp_weapon_scope_leave(&scope,&players[3]));
        CHECK(players[3].new_wepno==2);
        CHECK(players[1].new_wepno==other);
        CHECK(avp_mp_weapon_native_capture(&after));
        CHECK(equal(&host,&after));
    }
    /* R15: Fast-Equip must retain the exact native move-out/move-in frames
     * and execute them at 2x presentation speed, not skip to frame0.
     * Both runs start from an IDENTICAL settled weapon snapshot. */
    {
        AvpMpWeaponEngineState ready,step_state;
        unsigned elapsed[2]={0,0};
        player_type=PT_HUMAN;
        CHECK(avp_mp_weapon_native_restore(&host));
        cur_wepno=1;new_wepno=0;wep_fire=0;wep_desel=0;
        new_weapon();
        for(unsigned t=0;t<35u;t++){
            CHECK(avp_mp_weapon_native_capture(&step_state));
            if(!step_state.wep_animptr)break;
            update_wep();
        }
        CHECK(avp_mp_weapon_native_capture(&ready));
        CHECK(!ready.wep_animptr && ready.wep_y==0);
        for(unsigned mode=0;mode<2u;mode++){
            CHECK(avp_mp_weapon_native_restore(&ready));
            new_wepno=2;
            avp_mazescrn_mp_fast_equip((int)mode);
            for(unsigned tick=1;tick<=70u;tick++){
                update_wep();
                CHECK(avp_mp_weapon_native_capture(&step_state));
                if(tick==1u){
                    CHECK(step_state.cur_wepno==1);
                    CHECK(step_state.wep_animptr!=NULL);
                }
                if(cur_wepno==2 && !step_state.wep_animptr && !wep_desel){
                    elapsed[mode]=tick;
                    CHECK(step_state.wep_y==0);
                    break;
                }
            }
            CHECK(elapsed[mode]>0);
        }
        CHECK(elapsed[1]>1u);
        CHECK(elapsed[1]==(elapsed[0]+1u)/2u);
        avp_mazescrn_mp_fast_equip(0);
        /* A firing weapon's owned sound must stop immediately at death. */
        CHECK(avp_mp_weapon_native_restore(&ready));
        wep_fire=1;
        update_wep();
        CHECK(avp_mp_weapon_native_capture(&step_state));
        CHECK(step_state.wepfxID==0xAABBu);
        avp_mazescrn_mp_stop_weapon_audio();
        CHECK(last_killed_weapon_sound==0xAABBu);
        CHECK(wep_fire==0 && wait_state==0);
        CHECK(avp_mp_weapon_native_capture(&step_state));
        CHECK(step_state.wepfxID==0);
        CHECK(avp_mp_weapon_native_restore(&host));
    }
    /* R18: all Predator combat weapons remain usable in Deathmatch even
     * when original honour has fallen below its single-player thresholds.
     * With the host modifier OFF, the original revocation stays intact. */
    {
        player_type=PT_PREDATOR;
        cur_weps=0x3eu;
        CHECK(avp_mp_weapons_native_set_index(3u));
        score=0;
        avp_weapons_mp_predator_deathmatch(1);
        PredAvail();
        CHECK((cur_weps & 0x1eu)==0x1eu);
        CHECK(avp_mp_weapons_native_get_index()==3u);
        avp_weapons_mp_predator_deathmatch(0);
        PredAvail();
        CHECK((cur_weps & 0x0eu)==0u); /* retail honour revocation restored */
        CHECK(avp_mp_weapons_native_get_index()==0u);
        player_type=PT_HUMAN;
        score=0;
        CHECK(avp_mp_weapon_native_restore(&host));
    }
    /* R23: the actual original weapon-cycle routine must receive a source
     * NEXT_WEAPON edge from each of the 16 independent actor lanes. The
     * R22 AI-only test passed even though the host dropped P5-P16 actions.
     * A separate original MAZESCRN weapon state is scoped for every bot
     * and the original avp_weapons_cycle() selects its next weapon. */
    {
        uint32_t prior[16]={0};
        AvpMpWeaponEngineState predator[16];
        s16 other=players[2].new_wepno;
        for(unsigned i=0;i<16u;i++)predator[i]=players[2];
        for(unsigned i=0;i<16u;i++){
            int direction=avp_mp_input_weapon_cycle_edge(
                1u<<AVP_MP_NEXT_WEAPON,&prior[i]);
            CHECK(direction==1);
            player_type=PT_PREDATOR;
            CHECK(avp_mp_weapon_scope_enter(&scope,&predator[i]));
            cur_weps=0x1eu;
            new_wepno=4;
            avp_weapons_cycle(direction,4);
            CHECK(new_wepno==1);
            CHECK(avp_mp_weapon_scope_leave(&scope,&predator[i]));
            CHECK(predator[i].new_wepno==1);
        }
        CHECK(players[2].new_wepno==other);
        player_type=PT_HUMAN;
        CHECK(avp_mp_weapon_native_capture(&after));
        CHECK(equal(&host,&after));
    }
    /* Invalid live machine state must NOT contaminate the original host. */
    CHECK(avp_mp_weapon_scope_enter(&scope,&players[0]));
    num_weps=7;
    CHECK(!avp_mp_weapon_scope_leave(&scope,&players[0]));
    CHECK(avp_mp_weapon_native_capture(&after));
    CHECK(equal(&host,&after));
    bad=players[0];bad.valid=0;
    CHECK(!avp_mp_weapon_scope_enter(&scope,&bad));
    bad=players[0];bad.cur_def=(const AvpWeaponDef *)(uintptr_t)1;
    CHECK(!avp_mp_weapon_native_restore(&bad));
    bad=players[0];bad.wep_animptr=(const AvpWepCmd *)(uintptr_t)1;
    CHECK(!avp_mp_weapon_native_restore(&bad));
    bad=players[0];bad.pred_unlock_index=9;
    CHECK(!avp_mp_weapon_native_restore(&bad));
    CHECK(!avp_mp_weapon_native_restore(NULL));
    CHECK(!avp_mp_weapon_native_capture(NULL));
    CHECK(avp_mp_weapon_native_capture(&after));
    CHECK(equal(&host,&after));
    /* R64: real MAZESCRN shotgun script, not a synthesized button press.
     * Pre/post UpdtScrOverlays snapshots must detect ammo spent exactly on
     * the FIRE tick, and no extra shot while the weapon animates/reloads. */
    {
        AvpMpWeaponEngineState pre,post;
        unsigned blasts=0;
        player_type=PT_HUMAN;
        cur_wepno=1;
        new_wepno=0;
        cur_weps=0x1eu;
        num_weps=4;
        wep_fire=0;
        new_weapon();
        for(unsigned tick=0;tick<40u;tick++){
            CHECK(avp_mp_weapon_native_capture(&post));
            if(!post.wep_animptr)break;
            update_wep();
        }
        CHECK(avp_mp_weapon_native_capture(&post));
        CHECK(!post.wep_animptr && !post.mp_equip_phase);
        ammo_info[0].cur=7;
        avp_mazescrn_set_shot_callback(shot_stub);
        wep_fire=1;
        for(unsigned tick=0;tick<25u;tick++){
            CHECK(avp_mp_weapon_native_capture(&pre));
            UpdtScrOverlays();
            CHECK(avp_mp_weapon_native_capture(&post));
            {
                unsigned fired=avp_mp_sprite_marine_shot_event(1,1,
                    avp_mp_sprite_marine_weapon_ready(1,post.new_wepno,
                        post.wep_desel,post.mp_equip_phase),
                    pre.cur_wepno==1 && post.cur_wepno==1,
                    pre.ammo_info[0].cur,post.ammo_info[0].cur);
                if(fired){
                    CHECK(pre.ammo_info[0].cur==post.ammo_info[0].cur+1u);
                    ++blasts;
                }else CHECK(pre.ammo_info[0].cur==post.ammo_info[0].cur);
            }
        }
        CHECK(blasts>=1u);
        CHECK(blasts==7u-ammo_info[0].cur);
        CHECK(!avp_mp_sprite_marine_shot_event(1,1,1,1,
                ammo_info[0].cur,ammo_info[0].cur));
        avp_mazescrn_set_shot_callback(NULL);
        wep_fire=0;
        CHECK(avp_mp_weapon_native_restore(&host));
    }
    /* R871: instant attacks spend one shell per FIRE event,
     * and disabling the cheat restores the original weapon cadence. */
    {
        unsigned spent[3]={0};
        for(unsigned run=0;run<3;run++){
            AvpMpWeaponEngineState ready;
            unsigned changed=0;
            player_type=PT_HUMAN;cur_wepno=1;new_wepno=0;cur_weps=0x1eu;
            num_weps=4;hugkill=hug_recov=0;wep_fire=0;
            avp_mazescrn_set_rapid_fire(run==1);new_weapon();
            for(unsigned tick=0;tick<40;tick++)update_wep();
            CHECK(avp_mp_weapon_native_capture(&ready));CHECK(!ready.wep_animptr);
            ammo_info[0].cur=100;wep_fire=1;
            avp_mazescrn_set_shot_callback(shot_stub);
            for(unsigned tick=0;tick<80;tick++){
                UpdtScrOverlays();
                if(run==1){
                    AvpMpWeaponEngineState pose;CHECK(avp_mp_weapon_native_capture(&pose));
                    CHECK(ammo_info[0].cur==99u-tick);
                    if(!tick)ready=pose;
                    if(pose.over_id!=ready.over_id&&pose.wep_y!=ready.wep_y)++changed;
                }
            }
            spent[run]=100-ammo_info[0].cur;
            wep_fire=0;
            if(run==1){CHECK(changed>0);for(unsigned i=0;i<40;i++)UpdtScrOverlays();CHECK(ammo_info[0].cur==20);CHECK(avp_mp_weapon_native_capture(&ready));CHECK(!ready.wep_animptr&&!ready.use1_visible);}
            avp_mazescrn_set_shot_callback(NULL);
        }
        CHECK(spent[0]>0&&spent[1]==80&&spent[2]==spent[0]);
        printf("R871 shotgun shells in 80 ticks: retail %u rapid %u restored %u\n",spent[0],spent[1],spent[2]);
        avp_mazescrn_set_rapid_fire(0);
    }
    /* All eleven attack weapons: skip windup, continue native animation,
     * dispatch exactly one hit or projectile per tick and stop on release. */
    {
        unsigned cases=0;
        const s16 species[]={PT_HUMAN,PT_ALIEN,PT_PREDATOR};
        const unsigned counts[]={4,3,4};
        for(unsigned si=0;si<3;si++)for(unsigned weapon=1;weapon<=counts[si];weapon++){
            AvpMpWeaponEngineState held,pose;
            player_type=species[si];num_weps=si==2?6:counts[si];cur_weps=0x7e;
            cur_wepno=(s16)weapon;new_wepno=0;hugkill=hug_recov=0;wep_fire=0;
            InitWeps();fill_weps();avp_mazescrn_set_rapid_fire(1);new_weapon();
            for(unsigned i=0;i<40;i++)update_wep();
            CHECK(avp_mp_weapon_native_capture(&pose)&&!pose.wep_animptr);
            ammo_info[weapon-1].cur=player_type==PT_HUMAN?100:AVP_APAMM_MAX;
            avp_mazescrn_set_shot_callback(shot_stub);wep_fire=1;
            hit_count=projectile_count=0;
            unsigned projectile=(si==0&&weapon==3)||(si==2&&(weapon==2||weapon==3));
            player_vel=0x1000;InitSwing();
            const unsigned ticks=si==0?80:5;
            for(unsigned i=0;i<ticks;i++){
                UpdtScrOverlays();CHECK(avp_mp_weapon_native_capture(&pose));
                CHECK(projectile_count==(projectile?i+1:0)&&hit_count==(projectile?0:i+1));
                if(!i)held=pose;
                if(i==1)CHECK(pose.swing_angle!=held.swing_angle);
            }
            if(si==0)CHECK(ammo_info[weapon-1].cur==20);
            wep_fire=0;for(unsigned i=0;i<40;i++)UpdtScrOverlays();CHECK(avp_mp_weapon_native_capture(&pose)&&!pose.wep_animptr);
            CHECK(hit_count+projectile_count==ticks);++cases;
            if(si==0&&weapon==3)printf("R871 flamethrower: %u projectile dispatches in %u ticks\n",projectile_count,ticks);
            player_vel=0;
        }
        avp_mazescrn_set_rapid_fire(0);avp_mazescrn_set_shot_callback(NULL);
        printf("PASS R871 instant delivery and active motion: %u weapons\n",cases);
    }
    CHECK(facehug_recovery_r589()==0);
    CHECK(alien_bot_native_r674()==0);
    puts("PASS: real Jaguar shotgun FIRE/ammo event, native weapon script contexts, host restoration, pointer rejection");
    return 0;
}
