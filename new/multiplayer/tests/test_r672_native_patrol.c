/* R672: native movement along six nearby open-room patrol objectives. */
/* Dry one-cell choke, distinct destinations, native MovePlayer with synthetic
 * floor/peer collision predicate reused from dense acid stress. */
#define SafePos fixture_unused_safe_pos
#define main r464_fixture_main
#include "../../pc_video/tests/test_analog_velocity_r464.c"
#undef main
#undef SafePos
#include "local_mp_bot.h"
#include "local_mp_bot_targeting.h"
#include "local_mp_input.h"
#include "local_mp_move_guard.h"
#include "local_mp_deathmatch.h"
extern s16 acc_shift;
extern void avp_player_host_movement_speed(int,int);
#include <math.h>
#include <string.h>
extern void avp_player_host_analog_aim(int,float,float,float);
extern void avp_player_host_aim_options(int,int);
extern void avp_player_host_live_heading(int,u32);
extern s16 max_avel;
#define W 64
static uint8_t cells[W*W*8],flags[256],risk[4096];
static AvpMpBotProp peers[64];
static unsigned peer_count;
static int floor_at(int x,int y){return x>=0&&y>=0&&x<W&&y<W&&cells[8*(y*W+x)+5];}
u8 SafePos(u8 h,s32 px,s32 py,u16 w){(void)h;(void)w;double x=px/65536.0,y=py/65536.0;for(unsigned i=0;i<peer_count;i++)if(llabs((long long)px-peers[i].x)<peers[i].halfwidth && llabs((long long)py-peers[i].y)<peers[i].halfwidth)return AVP_COLL_WALL;int cx=(int)floor(x),cy=(int)floor(y);double a=x-cx,b=y-cy;return floor_at(cx,cy)&&(a>=.3125||floor_at(cx-1,cy))&&(a<=.6875||floor_at(cx+1,cy))&&(b>=.3125||floor_at(cx,cy-1))&&(b<=.6875||floor_at(cx,cy+1))?AVP_COLL_SAFE:AVP_COLL_WALL;}
static void apply_cmd(AvpMpPlayerCommand *c,int sp){
 joy_cur=UINT32_MAX;
 unsigned a=c->digital_actions;
 if(a&(1u<<AVP_MP_FORWARD))joy_cur&=~(1u<<JOY_UP);
 if(a&(1u<<AVP_MP_BACKWARD))joy_cur&=~(1u<<JOY_DOWN);
 if(a&((1u<<AVP_MP_STRAFE_LEFT)|(1u<<AVP_MP_STRAFE_RIGHT))){joy_cur&=~(1u<<(sp==4?OPTION:FIRE_C));if(a&(1u<<AVP_MP_STRAFE_LEFT))joy_cur&=~(1u<<JOY_LEFT);if(a&(1u<<AVP_MP_STRAFE_RIGHT))joy_cur&=~(1u<<JOY_RIGHT);}
 avp_player_host_aim_options(1,0);avp_player_host_analog_aim(1,c->analog_turn,c->analog_turn_sensitivity,c->analog_turn_speed);
 avp_player_host_analog_motion((c->analog_axis_mask&3u)!=0,c->analog_forward,c->analog_strafe);
 sin_ang=sine((u16)(centre_angle>>16));cos_ang=sine((u16)((centre_angle>>16)+0x4000));MovePlayer();
}
static void patrol(int sp,unsigned heading,unsigned variant){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    v.player_species=sp/4;v.player_energy=v.max_energy=1000;v.has_target=1;
    v.goal=AVP_MP_BOT_PATROL;v.observed_world_level=2;v.player_index=1;
    init(sp,heading,0);x_pos=20*65536+32768;y_pos=20*65536+32768;
    static const unsigned targets[2][6][2]={{{23,22},{26,24},{29,22},{32,24},{35,22},{38,24}},{{22,23},{24,26},{22,29},{24,32},{22,35},{24,38}}};
    unsigned arrived=0,stops=0,idle=0,was_moving=0,t=0;double travel=0,turning=0;
    for(t=1;t<=500 && arrived<6;t++){
        v.target_x=(targets[variant][arrived][0]<<16)|32768;v.target_y=(targets[variant][arrived][1]<<16)|32768;
        if(llabs((long long)x_pos-v.target_x)<45875 && llabs((long long)y_pos-v.target_y)<45875){
            arrived++;if(arrived==6)break;v.target_x=(targets[variant][arrived][0]<<16)|32768;v.target_y=(targets[variant][arrived][1]<<16)|32768;
            s.immobile_ticks=s.evade_ticks=s.last_motion=0;
        }
        v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.tick=t;
        AvpMpPlayerCommand c;avp_mp_bot_step_precise(&s,&v,0,&c);
        const u32 bx=x_pos,by=y_pos,bh=centre_angle;apply_cmd(&c,sp);
        travel+=hypot((double)x_pos-bx,(double)y_pos-by)/65536.;
        turning+=fabs((double)(int32_t)(centre_angle-bh))*360.0/4294967296.;
        unsigned moving=(c.actions&((1u<<AVP_MP_FORWARD)|(1u<<AVP_MP_BACKWARD)|(1u<<AVP_MP_STRAFE_LEFT)|(1u<<AVP_MP_STRAFE_RIGHT)))!=0;
        idle+=!moving;stops+=was_moving&&!moving;was_moving=moving;
    }
    printf("patrol species=%d heading=%u variant=%u arrivals=%u ticks=%u idle=%u stops=%u travel=%.4f turn=%.2f\n",sp,heading,variant,arrived,t-1,idle,stops,travel,turning);fflush(stdout);
    assert(arrived==6 && idle==0 && stops==0);
    if(!getenv("AVP_PATROL_REPORT_ONLY"))assert(turning<(sp==4?510.0:400.0));
}
static void damage_turn(int sp){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(sp,0,0);x_pos=20*65536+32768;y_pos=20*65536+32768;
    v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.player_species=sp/4;
    v.player_energy=v.max_energy=1000;v.observed_world_level=2;v.player_index=1;
    v.goal=AVP_MP_BOT_HOSTILE;v.has_target=v.hostile_target=v.target_visible=1;
    v.target_energy_positive=1;v.target_x=x_pos;v.target_y=y_pos+3*65536;
    v.current_weapon=2;v.tick=1;avp_mp_bot_step_precise(&s,&v,max_avel,&c);
    assert(c.analog_turn_speed==1.0f);
    v.tick=2;v.player_energy=990;avp_mp_bot_step_precise(&s,&v,max_avel,&c);
    assert(c.analog_turn_speed==2.0f);unsigned side=s.damage_side;
    const u32 old=centre_angle;apply_cmd(&c,sp);
    const double turn=fabs((double)(int32_t)(centre_angle-old))*360.0/4294967296.;
    assert(turn>max_avel*360.0/65536.*1.9);
    v.tick=3;v.player_energy=980;v.x=x_pos;v.y=y_pos;v.heading=centre_angle;
    avp_mp_bot_step_precise(&s,&v,max_avel,&c);assert(s.damage_side==side);
    v.tick=40;avp_mp_bot_step_precise(&s,&v,max_avel,&c);assert(c.analog_turn_speed==1.0f);
    printf("damage reaction species=%d turn=%.3f degrees\n",sp,turn);
}
/* A rear shooter is acquired after a real damage cue, with a second shooter
 * in front. Feed the same contact helpers as the host to the real bot planner
 * and native MovePlayer; weapon requests are observed, not simulated hits. */
static void rear_combat(int sp,unsigned heading,unsigned slot,unsigned moving){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    AvpMpBotHitCue cue={0};AvpMpBotCombatLock lock={0};AvpMpBotContact seen[68]={0};
    const unsigned other=(slot+1u)%68u;
    const double a=heading*6.283185307179586/65536.;
    const u32 cx=32*65536+32768,cy=32*65536+32768;
    u32 rearx=(u32)(cx-3.5*65536*cos(a)),reary=(u32)(cy+3.5*65536*sin(a));
    double direction=0.0;
    const u32 frontx=(u32)(cx+2.5*65536*cos(a)),fronty=(u32)(cy-2.5*65536*sin(a));
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(sp,heading,0);x_pos=cx;y_pos=cy;
    v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.player_species=sp/4;
    v.player_energy=v.max_energy=1000;v.observed_world_level=2;v.player_index=1;
    v.deathmatch=1;v.current_weapon=2;v.predator_owned=1u<<2;
    v.marine_inventory_valid=1;v.marine_owned=1u<<2;v.marine_ammo[1]=100;
    v.tick=1;avp_mp_bot_step_precise(&s,&v,max_avel,&c);
    unsigned first_fire=0,fire=0,switches=0;
    for(unsigned tick=2;tick<=24;tick++){
        v.tick=tick;v.x=x_pos;v.y=y_pos;v.heading=centre_angle;
        if(moving && tick>2){
            if(tick==3)direction=(int32_t)(centre_angle-(heading<<16))>0?1.0:-1.0;
            double b=a+direction*(tick-2)*0.065;
            rearx=(u32)(cx-3.5*65536*cos(b));reary=(u32)(cy+3.5*65536*sin(b));
        }
        if(tick==2 || (tick<=12 && tick%2==0)){
            v.player_energy-=5;
            avp_mp_bot_hit_record(&cue,&lock,tick==2?slot:other,0,2,tick==2?7:8,tick);
        }
        const int sight=avp_bot_in_view(v.heading,v.x,v.y,rearx,reary) ||
            (avp_mp_bot_hit_recent(&cue,slot,2,7,tick) &&
             avp_bot_nearby_peripheral(v.x,v.y,rearx,reary,AVP_BOT_SIGHT_TILES));
        avp_bot_contact_update(&seen[slot],2,7,tick,rearx,reary,sight,0);
        avp_bot_contact_update(&seen[other],2,8,tick,frontx,fronty,
            avp_bot_in_view(v.heading,v.x,v.y,frontx,fronty),0);
        if(!avp_mp_bot_lock_keep(&lock,seen,68,2,tick)){
            const unsigned pick=avp_mp_bot_hit_recent(&cue,slot,2,7,tick)&&seen[slot].sight?slot:
                (seen[other].sight?other:slot);
            avp_mp_bot_lock_acquire(&lock,&seen[pick],pick,2,tick);
        }
        const unsigned pick=lock.slot;
        switches+=pick!=slot;
        v.goal=AVP_MP_BOT_HOSTILE;v.has_target=v.hostile_target=1;
        v.target_visible=seen[pick].sight;v.combat_committed=lock.valid;
        v.target_energy_positive=1;v.target_slot=300u+pick;
        v.target_x=seen[pick].x;v.target_y=seen[pick].y;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);
        if(c.actions&(1u<<AVP_MP_FIRE)){
            assert(v.target_visible);
            if(pick==slot){if(!first_fire)first_fire=tick;fire++;}
        }
        apply_cmd(&c,sp);
    }
    printf("rear combat species=%d heading=%u slot=%u moving=%u first_fire=%u fire_ticks=%u wrong_target_ticks=%u\n",sp,heading,slot,moving,first_fire,fire,switches);
    fflush(stdout);
    if(!getenv("AVP_COMBAT_REPORT_ONLY"))assert(first_fire && first_fire<=16 && fire>=4 && switches==0);
}
/* R674: sustained damage must not turn melee Predator pursuit into a
 * perpetual side-step. Real MovePlayer; damage is injected and the native
 * Fire request counted, not an artificial hit or killed opponent. */
static void predator_melee_pursuit(unsigned weapon,unsigned behavior,unsigned heading,unsigned moving,unsigned collision){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(8,heading,0);x_pos=26*65536+32768;y_pos=26*65536+32768;
    v.player_species=AVP_MP_PREDATOR;v.current_weapon=weapon;v.predator_owned=0x1eu;
    v.player_energy=v.max_energy=2000;v.observed_world_level=2;v.player_index=32;
    v.goal=AVP_MP_BOT_HOSTILE;v.has_target=v.hostile_target=v.target_visible=1;
    v.target_energy_positive=v.target_is_marine=v.deathmatch=1;v.target_slot=367;
    v.behavior=behavior;
    const double a=heading*6.283185307179586/65536.;
    const double fx=cos(a),fy=-sin(a);
    double tx=x_pos/65536.+3.5*fx,ty=y_pos/65536.+3.5*fy;
    unsigned first_fire=0,fire=0,overlaps=0;
    v.player_collision_disabled=!collision;
    for(unsigned tick=1;tick<=100;tick++){
        if(moving==1 && tick<42){tx+=0.025*fx;ty+=0.025*fy;}
        if(moving==2){tx+=0.085*fx;ty+=0.085*fy;}
        v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.tick=tick;
        v.target_x=(u32)(tx*65536.);v.target_y=(u32)(ty*65536.);
        if(collision){
            peer_count=1;peers[0]=(AvpMpBotProp){v.target_x,v.target_y,AVP_MP_PEER_CLEARANCE};
            v.props[0]=peers[0];v.prop_count=1;v.nearby_peer_valid=1;
            v.nearby_peer_x=v.target_x;v.nearby_peer_y=v.target_y;
        }
        if(tick%2==0)v.player_energy-=10;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);
        if(c.actions&(1u<<AVP_MP_FIRE)){if(!first_fire)first_fire=tick;fire++;}
        apply_cmd(&c,8);
        if(collision && llabs((long long)x_pos-v.target_x)<AVP_MP_PEER_CLEARANCE &&
           llabs((long long)y_pos-v.target_y)<AVP_MP_PEER_CLEARANCE)overlaps++;
    }
    printf("R675 melee predator weapon=%u behavior=%u heading=%u moving=%u collision=%u first_fire=%u fire_ticks=%u distance=%.3f overlaps=%u\n",weapon,behavior,heading,moving,collision,first_fire,fire,hypot(tx-x_pos/65536.,ty-y_pos/65536.),overlaps);fflush(stdout);
    if(!getenv("AVP_MELEE_REPORT_ONLY"))assert(first_fire && first_fire<80 && fire>=(moving==2?30u:10u) && !overlaps);
}
/* Real Alien MovePlayer, with a fully drawn claw and fixed fatigue
 * observation. Counts eligible swipe commands (not simulated damage).
 * Native bite/tail draw and FIRE scripts are tested separately. */
static void alien_melee_pursuit(unsigned heading,unsigned collision,unsigned cocoon){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(4,heading,0);x_pos=26*65536+32768;y_pos=26*65536+32768;
    v.player_species=AVP_MP_ALIEN;v.current_weapon=2;v.alien_weapon_valid=1;
    v.alien_charge[1]=65535;v.max_energy=2000;v.player_energy=cocoon?1200:2000;v.observed_world_level=2;
    v.player_index=67;v.goal=cocoon?AVP_MP_BOT_COCOON:AVP_MP_BOT_HOSTILE;v.has_target=v.hostile_target=v.target_visible=1;
    v.target_energy_positive=v.target_is_marine=1;v.deathmatch=!cocoon;v.target_slot=cocoon?7:367;
    v.player_collision_disabled=!collision;
    const double a=heading*6.283185307179586/65536.,fx=cos(a),fy=-sin(a);
    double tx=x_pos/65536.+3.5*fx,ty=y_pos/65536.+3.5*fy;
    unsigned first=0,swipes=0,overlaps=0;
    for(unsigned tick=1;tick<=100;tick++){
        tx+=0.085*fx;ty+=0.085*fy;
        v.tick=tick;v.x=x_pos;v.y=y_pos;v.heading=centre_angle;
        v.target_x=(u32)(tx*65536.);v.target_y=(u32)(ty*65536.);
        if(collision){peer_count=1;peers[0]=(AvpMpBotProp){v.target_x,v.target_y,cocoon==2?(50u<<9)*85u/100u:AVP_MP_PEER_CLEARANCE};
            v.props[0]=peers[0];v.prop_count=1;v.nearby_peer_valid=cocoon!=2;
            v.nearby_peer_x=v.target_x;v.nearby_peer_y=v.target_y;}
        if(tick%2==0)v.player_energy-=10;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);
        if(c.digital_actions&(1u<<AVP_MP_ALIEN_CLAW)){if(!first)first=tick;swipes++;}
        apply_cmd(&c,4);
        if(collision && llabs((long long)x_pos-v.target_x)<peers[0].halfwidth &&
           llabs((long long)y_pos-v.target_y)<peers[0].halfwidth)overlaps++;
    }
    printf("R678 alien retreat cocoon=%u heading=%u collision=%u first_swipe=%u swipe_ticks=%u overlaps=%u\n",cocoon,heading,collision,first,swipes,overlaps);fflush(stdout);
    if(!getenv("AVP_MELEE_REPORT_ONLY"))assert(first && first<80 && swipes>=10 && !overlaps);
}
/* A fallen Marine must still be approached to the original stun_death
 * proximity square, without issuing a weapon attack. */
static void fallen_cocoon_approach(unsigned heading){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(4,heading,0);x_pos=26*65536+32768;y_pos=26*65536+32768;
    v.player_species=AVP_MP_ALIEN;v.current_weapon=2;v.alien_weapon_valid=1;
    v.player_energy=1200;v.max_energy=2000;v.observed_world_level=2;
    v.player_index=67;v.goal=AVP_MP_BOT_COCOON;v.has_target=1;
    v.target_is_marine=v.target_is_stunned=1;v.target_slot=7;
    const double a=heading*6.283185307179586/65536.;
    v.target_x=(u32)(x_pos+1.5*65536*cos(a));v.target_y=(u32)(y_pos-1.5*65536*sin(a));
    unsigned attack=0,arrived=0;
    for(unsigned tick=1;tick<=100;tick++){
        v.tick=tick;v.x=x_pos;v.y=y_pos;v.heading=centre_angle;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);
        attack+=!!(c.digital_actions&((1u<<AVP_MP_FIRE)|(1u<<AVP_MP_ALIEN_CLAW)|
                   (1u<<AVP_MP_ALIEN_BITE)|(1u<<AVP_MP_ALIEN_TAIL)));
        apply_cmd(&c,4);
        if(llabs((long long)x_pos-v.target_x)<20*512 &&
           llabs((long long)y_pos-v.target_y)<20*512){arrived=tick;break;}
    }
    printf("R678 fallen cocoon heading=%u arrival=%u attacks=%u\n",heading,arrived,attack);fflush(stdout);
    assert(arrived && arrived<=10 && !attack);
}
/* Sideways retreat around the starting point; native movement with a
 * fixed weapon observation. Count command opportunities, not actual hits. */
static void lateral_melee(unsigned sp,unsigned heading,unsigned reverse,unsigned collision,unsigned variant){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(sp,heading,0);
    if(variant==3){
        avp_mp_dm_speed(1,&max_speed,&acc_shift);
        avp_player_host_movement_speed(0,1);
        v.fast_movement=!getenv("AVP_FAST_BASELINE");
    }x_pos=26*65536+32768;y_pos=26*65536+32768;
    v.player_species=sp/4;v.current_weapon=sp==4?2:variant==1?4:1;v.alien_weapon_valid=sp==4;
    v.alien_charge[1]=65535;v.predator_owned=0x1e;v.player_energy=v.max_energy=2000;
    v.observed_world_level=2;v.player_index=67;v.goal=AVP_MP_BOT_HOSTILE;
    v.has_target=v.hostile_target=v.target_visible=v.target_energy_positive=v.target_is_marine=v.deathmatch=1;
    v.target_slot=variant==2?7:367;v.deathmatch=variant!=2;v.player_collision_disabled=!collision;
    const unsigned half=variant==2?(50u<<9)*85u/100u:AVP_MP_PEER_CLEARANCE;
    const double a=heading*6.283185307179586/65536.;
    unsigned fire=0,first=0,overlaps=0;
    double tx=26.5+1.25*cos(a),ty=26.5-1.25*sin(a);
    for(unsigned tick=1;tick<=120;tick++){
        const double step=(reverse?-1:1)*(variant==4?0.016:0.065);
        const unsigned phase=variant==5?12u-(unsigned)abs((int)(tick%24u)-12):(unsigned)tick;
        const unsigned prior=variant==5?12u-(unsigned)abs((int)((tick-1u)%24u)-12):tick-1u;
        const double ang=variant==5?a+phase*step:a+(reverse?-1:1)*tick*(variant==4?0.016:0.065);
        const double prev=variant==5?a+prior*step:ang-(reverse?-1:1)*(variant==4?0.016:0.065);
        const double nx=tx+1.25*(cos(ang)-cos(prev)),ny=ty-1.25*(sin(ang)-sin(prev));
        if(!collision || fabs(nx-x_pos/65536.)>=half/65536. || fabs(ty-y_pos/65536.)>=half/65536.)tx=nx;
        if(!collision || fabs(tx-x_pos/65536.)>=half/65536. || fabs(ny-y_pos/65536.)>=half/65536.)ty=ny;
        v.target_x=(u32)(tx*65536.);v.target_y=(u32)(ty*65536.);
        v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.tick=tick;
        if(collision){peer_count=1;peers[0]=(AvpMpBotProp){v.target_x,v.target_y,half};v.props[0]=peers[0];v.prop_count=1;v.nearby_peer_valid=variant!=2;v.nearby_peer_x=v.target_x;v.nearby_peer_y=v.target_y;}
        if(tick%2==0)v.player_energy-=10;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);
        if(c.actions&(1u<<(sp==4?AVP_MP_ALIEN_CLAW:AVP_MP_FIRE))){fire++;if(!first)first=tick;}
        apply_cmd(&c,sp);
        if(collision && llabs((long long)x_pos-v.target_x)<half && llabs((long long)y_pos-v.target_y)<half)overlaps++;
    }
    printf("R680 lateral variant=%u species=%u heading=%u reverse=%u collision=%u first=%u fire=%u overlaps=%u\n",variant,sp,heading,reverse,collision,first,fire,overlaps);fflush(stdout);
    if(!getenv("AVP_LATERAL_REPORT_ONLY")){
        /* NPC collision stays enabled independently of peer collision.
         * Fast Movement is native 2x physics, not synthetic displacement. */
        const unsigned minimum=variant==3?(sp==4?85u:84u):
            variant==5?(sp==4?97u:86u):variant==4?100u:variant==2?110u:collision?80u:110u;
        assert(first && first<=20 && fire>=minimum && !overlaps);
    }
}
/* A remembered enemy at the end of an L corridor. No hidden coordinate
 * updates: the observation remains fixed until the last seen square is reached. */
static void corner_memory(unsigned sp,unsigned h,unsigned hurt){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned x=20;x<=22;x++)cells[8*(20*W+x)+5]=1;
    for(unsigned y=20;y<=23;y++)cells[8*(y*W+22)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(sp,h,0);x_pos=20*65536+32768;y_pos=20*65536+32768;
    v.player_species=sp/4;v.current_weapon=sp==4?2:1;v.alien_weapon_valid=sp==4;
    v.predator_owned=0x1e;v.player_energy=v.max_energy=2000;
    v.observed_world_level=2;v.player_index=67;v.goal=AVP_MP_BOT_HOSTILE;
    v.behavior=2;v.has_target=v.hostile_target=v.target_energy_positive=v.target_is_marine=1;
    v.combat_committed=1;v.target_slot=367;v.deathmatch=1;
    v.target_x=22*65536+32768;v.target_y=22*65536+32768;
    unsigned arrival=0,fire=0;
    AvpMpBotCombatLock lock={0};AvpMpBotContact contact={0};
    avp_bot_contact_update(&contact,2,7,0,v.target_x,v.target_y,1,0);
    avp_mp_bot_lock_acquire(&lock,&contact,0,2,0);
    for(unsigned tick=1;tick<=40;tick++){
        /* Deliberately change hidden actual coordinates. No new sight. */
        avp_bot_contact_update(&contact,2,7,tick,42u<<16,42u<<16,0,0);
        assert(contact.x==v.target_x && contact.y==v.target_y);
        assert(avp_mp_bot_lock_keep_budget(&lock,&contact,1,2,tick,AVP_BOT_MEMORY_TICKS));
        v.tick=tick;v.x=x_pos;v.y=y_pos;v.heading=centre_angle;
        if(hurt && tick%2==0)v.player_energy-=5;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);
        fire+=!!(c.actions&((1u<<AVP_MP_FIRE)|(1u<<AVP_MP_ALIEN_CLAW)|(1u<<AVP_MP_ALIEN_BITE)|(1u<<AVP_MP_ALIEN_TAIL)));
        apply_cmd(&c,sp);
        if(hypot((double)x_pos-v.target_x,(double)y_pos-v.target_y)<32768.){arrival=tick;break;}
    }
    printf("R683 remembered corner species=%u heading=%u hurt=%u arrival=%u fire=%u pos=%.3f,%.3f\n",sp,h,hurt,arrival,fire,x_pos/65536.,y_pos/65536.);fflush(stdout);
    assert(!fire);
    if(!getenv("AVP_CORNER_REPORT_ONLY"))assert(arrival);
}
/* R687: native TestSpark at a marginal stationary melee position. The
 * original RNG, fixed-point box, width and health deduction are executed.
 * Clear-room wall tracing and the target's animation are fixture inputs;
 * this deliberately tests hit geometry, not weapon-script cadence. */
#include "amp.h"
#include "mazescrn.h"
static AvpAmp rim_amps[AVP_NUM_AMPS];
AvpAmp *amps_at=rim_amps;
#ifdef AVP_R689_NATIVE_SCRIPTS
#include "weapons.h"
u32 fire_angle;
#else
u32 fire_angle,fire_distance;
u16 fire_width;
s16 fire_damage,swing_x,cur_wepno;
#endif
u32 FireDistance(void){return 0;}
s32 sin_d0(u16 a){return sine(a);}
s32 cos_d0(u16 a){return sine((u16)(a+0x4000u));}
void make_spark_at(s32 x,s32 y,int blood){(void)x;(void)y;(void)blood;}
void make_spark_hit_at(s32 x,s32 y,const AvpAmp *a){(void)x;(void)y;(void)a;}
static void rim_melee(unsigned sp,unsigned heading,unsigned collision){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(sp,heading,0);x_pos=26*65536+32768;y_pos=26*65536+32768;
    v.player_species=sp/4;v.current_weapon=sp==4?2:4;v.alien_weapon_valid=sp==4;
    v.alien_charge[1]=65535;v.predator_owned=0x1e;v.player_energy=v.max_energy=2000;
    v.goal=AVP_MP_BOT_HOSTILE;v.has_target=v.hostile_target=v.target_visible=v.target_energy_positive=1;
    v.observed_world_level=2;v.target_slot=7;v.player_collision_disabled=!collision;
    const int32_t dx=(heading==0?0xb7f0:heading==32768?-0xb7f0:0);
    const int32_t dy=(heading==16384?-0xb7f0:heading==49152?0xb7f0:0);
    v.target_x=x_pos+dx;v.target_y=y_pos+dy;
    if(collision){peer_count=1;peers[0]=(AvpMpBotProp){v.target_x,v.target_y,AVP_MP_PEER_CLEARANCE};v.props[0]=peers[0];v.prop_count=1;v.nearby_peer_valid=1;v.nearby_peer_x=v.target_x;v.nearby_peer_y=v.target_y;}
    memset(rim_amps,0,sizeof rim_amps);AvpAmp *target=&rim_amps[7];
    target->host_static=1;target->flags=1u<<AMP_KILLABLE;target->xpos=v.target_x;target->ypos=v.target_y;target->energy=30000;
    cur_wepno=(s16)v.current_weapon;seed0=0x1245u;seed1=0x4567u;fire_damage=1;fire_distance=0x9000;fire_width=20;
    unsigned fired=0,hit=0,late_fired=0,late_hit=0,overlaps=0;
    for(unsigned tick=1;tick<=60;tick++){
        v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.tick=tick;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);apply_cmd(&c,sp);
        wep_fire=!!(c.actions&(1u<<(sp==4?AVP_MP_ALIEN_CLAW:AVP_MP_FIRE)));
        swing_x=(s16)((int)(tick%33u)-16);
        if(wep_fire){fired++;late_fired+=tick>20;unsigned connected=TestSpark()==target;hit+=connected;late_hit+=(tick>20)*connected;}
        if(collision && llabs((long long)x_pos-v.target_x)<AVP_MP_PEER_CLEARANCE && llabs((long long)y_pos-v.target_y)<AVP_MP_PEER_CLEARANCE)overlaps++;
    }
    printf("R687 rim species=%u heading=%u collision=%u fire=%u hit=%u late_fire=%u late_hit=%u overlap=%u distance=%.4f\n",sp,heading,collision,fired,hit,late_fired,late_hit,overlaps,hypot((double)x_pos-v.target_x,(double)y_pos-v.target_y)/65536.);fflush(stdout);
    assert(target->energy==30000-(int)hit && !overlaps);
    if(!getenv("AVP_RIM_REPORT_ONLY"))assert(late_fired>=36 && late_hit==late_fired);
}
/* R688: visible player target (current host AMP-slot boundary), with an
 * AMP proxy at the same coordinates for native TestSpark damage. The
 * target reverses its lateral travel every 24 ticks. This measures
 * command-conditioned rays, not actual weapon-animation or PvP cadence. */
static void moving_ray_melee(unsigned sp,unsigned heading,unsigned collision,unsigned variant){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(sp,heading,0);x_pos=26*65536+32768;y_pos=26*65536+32768;
    v.player_species=sp/4;v.current_weapon=sp==4?2:4;v.alien_weapon_valid=sp==4;
    v.alien_charge[1]=65535;v.predator_owned=0x1e;v.player_energy=v.max_energy=2000;
    v.goal=AVP_MP_BOT_HOSTILE;v.has_target=v.hostile_target=v.target_visible=v.target_energy_positive=1;
    v.observed_world_level=2;v.target_slot=AVP_NUM_AMPS+67u;v.deathmatch=1;v.target_is_marine=1;v.player_collision_disabled=!collision;
    const int32_t dx=(heading==0?0xb7f0:heading==32768?-0xb7f0:0);
    const int32_t dy=(heading==16384?-0xb7f0:heading==49152?0xb7f0:0);
    v.target_x=x_pos+dx;v.target_y=y_pos+dy;
    if(collision){peer_count=1;peers[0]=(AvpMpBotProp){v.target_x,v.target_y,AVP_MP_PEER_CLEARANCE};v.props[0]=peers[0];v.prop_count=1;v.nearby_peer_valid=1;v.nearby_peer_x=v.target_x;v.nearby_peer_y=v.target_y;}
    memset(rim_amps,0,sizeof rim_amps);AvpAmp *target=&rim_amps[7];
    target->host_static=1;target->flags=1u<<AMP_KILLABLE;target->xpos=v.target_x;target->ypos=v.target_y;target->energy=30000;
    cur_wepno=(s16)v.current_weapon;seed0=0x1245u;seed1=0x4567u;fire_damage=1;fire_distance=0x9000;fire_width=20;
    unsigned fired=0,hit=0,late_fired=0,late_hit=0,overlaps=0;
    const double a=heading*6.283185307179586/65536.;
    double tx=v.target_x/65536.,ty=v.target_y/65536.;
    for(unsigned tick=1;tick<=120;tick++){
        const double step=variant==0?0.018:0.065;
        const double sign=(tick%48u)<24u?1.0:-1.0;
        const double nx=tx+sin(a)*step*sign,ny=ty+cos(a)*step*sign;
        if(!collision || fabs(nx-x_pos/65536.)>=AVP_MP_PEER_CLEARANCE/65536. || fabs(ty-y_pos/65536.)>=AVP_MP_PEER_CLEARANCE/65536.)tx=nx;
        if(!collision || fabs(tx-x_pos/65536.)>=AVP_MP_PEER_CLEARANCE/65536. || fabs(ny-y_pos/65536.)>=AVP_MP_PEER_CLEARANCE/65536.)ty=ny;
        v.target_x=(u32)(tx*65536.);v.target_y=(u32)(ty*65536.);
        target->xpos=v.target_x;target->ypos=v.target_y;
        if(collision){peers[0].x=v.target_x;peers[0].y=v.target_y;v.props[0]=peers[0];v.nearby_peer_x=v.target_x;v.nearby_peer_y=v.target_y;}
        v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.tick=tick;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);apply_cmd(&c,sp);
        wep_fire=!!(c.actions&(1u<<(sp==4?AVP_MP_ALIEN_CLAW:AVP_MP_FIRE)));
        swing_x=(s16)((int)(tick%33u)-16);
        if(wep_fire){fired++;late_fired+=tick>20;unsigned connected=TestSpark()==target;hit+=connected;late_hit+=(tick>20)*connected;}
        if(collision && llabs((long long)x_pos-v.target_x)<AVP_MP_PEER_CLEARANCE && llabs((long long)y_pos-v.target_y)<AVP_MP_PEER_CLEARANCE)overlaps++;
    }
    printf("R688 moving variant=%u species=%u heading=%u collision=%u fire=%u hit=%u late_fire=%u late_hit=%u overlap=%u distance=%.4f\n",variant,sp,heading,collision,fired,hit,late_fired,late_hit,overlaps,hypot((double)x_pos-v.target_x,(double)y_pos-v.target_y)/65536.);fflush(stdout);
    assert(target->energy==30000-(int)hit && !overlaps);
    if(!getenv("AVP_MOVING_RAY_REPORT_ONLY"))assert(fired==120 && hit==fired);
}

/* Real projected MovePlayer, synthetic open room and linear native-speed
 * projectile path. Contact uses the host's inclusive 40-pixel square.
 * This isolates movement, not the complete AMP or multiplayer world tick. */
static unsigned projectile_run(unsigned sp,unsigned heading,unsigned weapon,unsigned dodge,unsigned rear)
{
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(sp,heading,0);x_pos=26*65536+32768;y_pos=26*65536+32768;
    v.player_species=sp/4;v.player_energy=v.max_energy=1000;
    v.observed_world_level=2;v.player_collision_disabled=1;
    v.goal=AVP_MP_BOT_PATROL;v.has_target=1;
    const double a=heading*6.283185307179586/65536.,dx=cos(a),dy=-sin(a);
    const int sign=rear?-1:1;
    v.target_x=x_pos+(int32_t)(dx*5*65536);v.target_y=y_pos+(int32_t)(dy*5*65536);
    AvpMpBotProjectile p={(int32_t)x_pos+(int32_t)(sign*dx*1.75*65536),
        (int32_t)y_pos+(int32_t)(sign*dy*1.75*65536),
        (int32_t)(-sign*dx*(weapon?15360:12288)),(int32_t)(-sign*dy*(weapon?15360:12288))};
    for(unsigned tick=1;tick<=24;tick++){
        v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.tick=tick;
        v.projectile_count=dodge;v.projectiles[0]=p;
        v.projectile_actor_vx=x_vel;v.projectile_actor_vy=y_vel;
        v.projectile_actor_max_speed=max_speed;v.projectile_actor_dec_shift=dec_shift;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);apply_cmd(&c,sp);
        for(unsigned phase=0;phase<2;phase++){
            if(llabs((long long)x_pos-p.x)<=(40u<<9) && llabs((long long)y_pos-p.y)<=(40u<<9))return 1;
            if(!phase){p.x+=p.vx;p.y+=p.vy;}
        }
    }
    return 0;
}
static void projectile_sweep(void)
{
    unsigned total=0,before=0,after=0,regress=0;
    for(unsigned sp=0;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=8192)
      for(unsigned w=0;w<2;w++)for(unsigned rear=0;rear<2;rear++){
        unsigned b=projectile_run(sp,h,w,0,rear),a=projectile_run(sp,h,w,1,rear);
        printf("R698 projectile species=%u heading=%u weapon=%u rear=%u base_hit=%u dodge_hit=%u\n",sp,h,w,rear,b,a);
        total++;before+=b;after+=a;regress+=!b&&a;
    }
    printf("R698 native movement projectile paths=%u hits before=%u after=%u regressions=%u\n",total,before,after,regress);
    assert(total==96 && before>after && !regress);
}
/* Controlled native MovePlayer + TestSpark, fixed attacker heading. */
static unsigned melee_dodge_run(unsigned sp,unsigned heading,unsigned lead,unsigned dodge,unsigned rear,unsigned far)
{
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(sp,heading,0);x_pos=26*65536+32768;y_pos=26*65536+32768;
    v.player_species=sp/4;v.player_energy=v.max_energy=1000;
    v.observed_world_level=2;v.player_collision_disabled=1;
    v.goal=AVP_MP_BOT_PATROL;v.has_target=1;
    const double a=heading*6.283185307179586/65536.,dx=cos(a),dy=-sin(a);
    const int sign=rear?-1:1;
    const int32_t ax=x_pos+(int32_t)(sign*dx*(far?.70:.62)*65536),ay=y_pos+(int32_t)(sign*dy*(far?.70:.62)*65536);
    const unsigned ah=(heading+(rear?0u:32768u))&65535u;
    v.target_x=x_pos+(int32_t)(dx*5*65536);v.target_y=y_pos+(int32_t)(dy*5*65536);
    for(unsigned tick=1;tick<=lead;tick++){
        v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.tick=tick;
        v.melee_windup_count=dodge;
        v.melee_windups[0]=(AvpMpBotMeleeWindup){ax,ay,0,0,ah<<16,lead-tick+1};
        v.projectile_actor_vx=x_vel;v.projectile_actor_vy=y_vel;
        v.projectile_actor_max_speed=max_speed;v.projectile_actor_dec_shift=dec_shift;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);apply_cmd(&c,sp);
    }
    const u32 tx=x_pos,ty=y_pos;
    init(8,ah,0);x_pos=ax;y_pos=ay;
    memset(rim_amps,0,sizeof rim_amps);AvpAmp *target=&rim_amps[7];
    target->host_static=1;target->flags=1u<<AMP_KILLABLE;target->xpos=tx;target->ypos=ty;target->energy=30000;
    cur_wepno=4;seed0=0x1245;seed1=0x4567;fire_damage=1;fire_distance=0x9000;fire_width=20;swing_x=0;wep_fire=1;
    return TestSpark()==target;
}
static void melee_dodge_sweep(void)
{
    unsigned total=0,before=0,after=0,regress=0;
    for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=8192)
      for(unsigned lead=1;lead<=3;lead++)for(unsigned rear=0;rear<2;rear++)for(unsigned far=0;far<2;far++){
        unsigned b=melee_dodge_run(sp,h,lead,0,rear,far),a=melee_dodge_run(sp,h,lead,1,rear,far);
        printf("R699 melee species=%u heading=%u lead=%u rear=%u far=%u base_hit=%u dodge_hit=%u\n",sp,h,lead,rear,far,b,a);
        total++;before+=b;after+=a;regress+=!b&&a;
    }
    printf("R699 native melee paths=%u hits before=%u after=%u regressions=%u\n",total,before,after,regress);fflush(stdout);
    assert(total==192 && before>after && !regress);
}
/* R700: mixed threats in open and confined rooms. Exercise actual
 * defender movement; melee uses native TestSpark at the saved strike pose.
 * Projectile is a linear path, not the entire AMP collision dispatcher. */
static unsigned mixed_dodge_run(unsigned sp,unsigned heading,unsigned room,unsigned moving,unsigned side,unsigned weapon,unsigned lead)
{
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    const int radius=room==0?8:room==1?1:room==2?0:2;
    for(int y=26-radius;y<=26+radius;y++)for(int x=26-radius;x<=26+radius;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(sp,heading,0);x_pos=26*65536+32768;y_pos=26*65536+32768;
    v.player_species=sp/4;v.player_energy=v.max_energy=1000;
    v.observed_world_level=2;v.player_collision_disabled=1;
    v.goal=AVP_MP_BOT_PATROL;v.has_target=1;
    const double a=heading*6.283185307179586/65536.,dx=cos(a),dy=-sin(a);
    const int sign=side?-1:1;
    if(room==3){
        /* Two stationary solid peer-sized obstacles, represented by the
         * same observation squares and native movement fixture predicate. */
        peer_count=v.prop_count=2;
        for(unsigned i=0;i<2;i++){
            const double side_sign=i?1.0:-1.0;
            peers[i]=(AvpMpBotProp){x_pos+(int32_t)(side_sign*dy*.95*65536),
                y_pos-(int32_t)(side_sign*dx*.95*65536),AVP_MP_PEER_CLEARANCE};
            v.props[i]=peers[i];
        }
    }
    const int32_t ax=x_pos+(int32_t)(dx*.65*65536),ay=y_pos+(int32_t)(dy*.65*65536);
    const int32_t avx=moving?(int32_t)(-dx*2048):0,avy=moving?(int32_t)(-dy*2048):0;
    const unsigned ah=(heading+32768u)&65535u;
    v.target_x=x_pos+(int32_t)(dx*(room==2?.15:1.0)*65536);v.target_y=y_pos+(int32_t)(dy*(room==2?.15:1.0)*65536);
    AvpMpBotProjectile p={(int32_t)x_pos+(int32_t)(sign*dy*1.10*65536),
        (int32_t)y_pos-(int32_t)(sign*dx*1.10*65536),
        (int32_t)(-sign*dy*(weapon?15360:12288)),(int32_t)(sign*dx*(weapon?15360:12288))};
    /* Confined cases represent a projectile already entering the room;
     * wall impact before entry is deliberately not simulated. */
    unsigned projectile_hit=0;u32 tx=0,ty=0;
    for(unsigned tick=1;tick<=12;tick++){
        v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.tick=tick;
        v.projectile_count=!projectile_hit;v.projectiles[0]=p;
        v.melee_windup_count=tick<=lead;
        v.melee_windups[0]=(AvpMpBotMeleeWindup){ax+(int32_t)(tick-1)*avx,ay+(int32_t)(tick-1)*avy,avx,avy,ah<<16,tick<=lead?lead-tick+1:0};
        v.projectile_actor_vx=x_vel;v.projectile_actor_vy=y_vel;
        v.projectile_actor_max_speed=max_speed;v.projectile_actor_dec_shift=dec_shift;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);apply_cmd(&c,sp);
        assert(SafePos(0,x_pos,y_pos,0)==AVP_COLL_SAFE);
        if(tick==(lead?lead:1u)){tx=x_pos;ty=y_pos;}
        for(unsigned phase=0;phase<2;phase++){
            if(llabs((long long)x_pos-p.x)<=(40u<<9) && llabs((long long)y_pos-p.y)<=(40u<<9))projectile_hit=1;
            if(!phase){p.x+=p.vx;p.y+=p.vy;}
        }
    }
    init(8,ah,0);x_pos=ax+(int32_t)lead*avx;y_pos=ay+(int32_t)lead*avy;
    memset(rim_amps,0,sizeof rim_amps);AvpAmp *target=&rim_amps[7];
    target->host_static=1;target->flags=1u<<AMP_KILLABLE;target->xpos=tx;target->ypos=ty;target->energy=30000;
    cur_wepno=4;seed0=0x1245;seed1=0x4567;fire_damage=1;fire_distance=0x9000;fire_width=20;swing_x=0;wep_fire=1;
    return projectile_hit|((lead && TestSpark()==target)<<1);
}
static void mixed_dodge_sweep(void)
{
    unsigned total=0,projectiles=0,melee=0;
    for(unsigned sp=0;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=8192)
      for(unsigned room=0;room<4;room++)for(unsigned moving=0;moving<2;moving++)
      for(unsigned side=0;side<2;side++)for(unsigned weapon=0;weapon<2;weapon++)for(unsigned lead=0;lead<=3;lead++){
        if(lead==1 || (sp==0 && (lead || moving)))continue;
        unsigned result=mixed_dodge_run(sp,h,room,moving,side,weapon,lead);
        printf("R700 mixed species=%u heading=%u room=%u moving=%u side=%u weapon=%u lead=%u projectile=%u melee=%u\n",sp,h,room,moving,side,weapon,lead,result&1u,result>>1);
        total++;projectiles+=result&1u;melee+=result>>1;
    }
    printf("R700 mixed total=%u projectile=%u melee=%u\n",total,projectiles,melee);fflush(stdout);
    assert(total==1664);
    if(!getenv("AVP_MIXED_DODGE_REPORT_ONLY"))assert(projectiles<=648 && melee<=576);
}
#ifdef AVP_R689_NATIVE_SCRIPTS
#define main r688_fixture_main
#endif
int main(void){mixed_dodge_sweep();if(getenv("AVP_MIXED_DODGE_ONLY"))return 0;melee_dodge_sweep();if(getenv("AVP_MELEE_DODGE_ONLY"))return 0;projectile_sweep();if(getenv("AVP_PROJECTILE_ONLY"))return 0;for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=16384)for(unsigned c=0;c<2;c++)for(unsigned v=0;v<2;v++)moving_ray_melee(sp,h,c,v);if(getenv("AVP_MOVING_RAY_ONLY"))return 0;for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=16384)for(unsigned c=0;c<2;c++)rim_melee(sp,h,c);if(getenv("AVP_RIM_ONLY"))return 0;for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=16384)for(unsigned hurt=0;hurt<2;hurt++)corner_memory(sp,h,hurt);if(getenv("AVP_CORNER_ONLY"))return 0;if(getenv("AVP_ZIGZAG_ONLY")){for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=8192)for(unsigned r=0;r<2;r++)lateral_melee(sp,h,r,1,5);return 0;}if(getenv("AVP_SLOW_ONLY")){for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=8192)for(unsigned r=0;r<2;r++)lateral_melee(sp,h,r,1,4);return 0;}for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=8192)for(unsigned r=0;r<2;r++)for(unsigned c=0;c<2;c++)lateral_melee(sp,h,r,c,0);for(unsigned h=0;h<65536;h+=8192)for(unsigned r=0;r<2;r++)for(unsigned c=0;c<2;c++)lateral_melee(8,h,r,c,1);for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=8192)for(unsigned r=0;r<2;r++)lateral_melee(sp,h,r,1,2);for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=8192)for(unsigned r=0;r<2;r++)lateral_melee(sp,h,r,1,3);for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=8192)for(unsigned r=0;r<2;r++)lateral_melee(sp,h,r,1,4);for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=8192)for(unsigned r=0;r<2;r++)lateral_melee(sp,h,r,1,5);if(getenv("AVP_LATERAL_ONLY"))return 0;for(unsigned h=0;h<65536;h+=8192)fallen_cocoon_approach(h);for(unsigned h=0;h<65536;h+=8192)for(unsigned c=0;c<2;c++)alien_melee_pursuit(h,c,0);for(unsigned h=0;h<65536;h+=8192)for(unsigned c=0;c<2;c++)alien_melee_pursuit(h,c,1);for(unsigned h=0;h<65536;h+=8192)alien_melee_pursuit(h,1,2);for(unsigned w=1;w<=4;w+=3)for(unsigned b=0;b<3;b++)for(unsigned h=0;h<65536;h+=8192)for(unsigned m=0;m<3;m++)for(unsigned c=0;c<2;c++)predator_melee_pursuit(w,b,h,m,c);for(int sp=0;sp<=8;sp+=8)for(unsigned h=0;h<65536;h+=16384)for(unsigned i=0;i<3;i++)for(unsigned m=0;m<2;m++)rear_combat(sp,h,(unsigned[]){0,32,67}[i],m);for(int sp=0;sp<=8;sp+=4)damage_turn(sp);for(int sp=0;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=32768)for(unsigned v=0;v<2;v++)patrol(sp,h,v);return 0;}
