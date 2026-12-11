/* R684: remembered melee pursuit through original native doors, synthetic map.
 * No hidden target samples, no injected door byte changes during pursuit. */
#define main movement_fixture_main
#define SafePos fixture_safe_pos
#define AMPCollisions fixture_amp_collisions
#define lift_key fixture_lift_key
#include "../../pc_video/tests/test_analog_velocity_r464.c"
#undef main
#undef SafePos
#undef AMPCollisions
#undef lift_key
#include "local_mp_bot.h"
#include "local_mp_input.h"
#include "local_mp_bot_targeting.h"
#include "hud_message.h"
#include "levels.h"
#include "amp.h"
#include <string.h>
#include <math.h>
extern s16 max_avel;
volatile u32 joy_edge;
s16 cur_level,new_level;
s32 new_x,new_y;
u32 levfx_ID;
u8 panel_list[AVP_MAX_PANELS];
u16 collmap[AVP_AMP_GRID_W*AVP_AMP_GRID_H];
AvpAmp *amp_data;
#define MSG(n) const AvpHudMessageStep avp_msg_##n[]={{0,{NULL,NULL,NULL}}}
MSG(pressure); MSG(notsecure); MSG(airlocked); MSG(jammed); MSG(jlift); MSG(escape); MSG(access_denied);
void avp_hudmsg_queue(const AvpHudMessageStep *m){(void)m;}
void avp_hudmsg_set_access_code(unsigned code){(void)code;}
u32 DoEffect(unsigned id){(void)id;return 1u;}
#include "../../../src/game/doors.c"
#define W 64u
#undef CELL
static uint8_t cells[W*W*8];
#define CELL(x,y) ((y)*W+(x))*8u
static void apply(AvpMpPlayerCommand *c,unsigned sp){
    unsigned a=c->digital_actions;
    joy_cur=UINT32_MAX;
    if(a&(1u<<AVP_MP_FORWARD))joy_cur&=~(1u<<JOY_UP);
    if(a&(1u<<AVP_MP_BACKWARD))joy_cur&=~(1u<<JOY_DOWN);
    if(a&((1u<<AVP_MP_STRAFE_LEFT)|(1u<<AVP_MP_STRAFE_RIGHT))){
        joy_cur&=~(1u<<(sp==PT_ALIEN?OPTION:FIRE_C));
        if(a&(1u<<AVP_MP_STRAFE_LEFT))joy_cur&=~(1u<<JOY_LEFT);
        if(a&(1u<<AVP_MP_STRAFE_RIGHT))joy_cur&=~(1u<<JOY_RIGHT);
    }
    avp_player_host_aim_options(1,0);
    avp_player_host_analog_aim(1,c->analog_turn,c->analog_turn_sensitivity,c->analog_turn_speed);
    avp_player_host_analog_motion((c->analog_axis_mask&3u)!=0,c->analog_forward,c->analog_strafe);
    sin_ang=sine((u16)(centre_angle>>16));cos_ang=sine((u16)((centre_angle>>16)+0x4000));
    MovePlayer();
    new_pos=CELL(x_pos>>16,y_pos>>16);
    joy_cur=joy_edge=(a&(1u<<AVP_MP_USE))?~(1u<<FIRE_B):UINT32_MAX;
    DoorKeys();MoveDoors();
}
static unsigned run(unsigned sp,unsigned heading,unsigned hurt,unsigned count){
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    AvpMpBotCombatLock lock={0};AvpMpBotContact contact={0};
    memset(cells,0,sizeof cells);memset(collmap,0,sizeof collmap);
    memset(panel_list,0,sizeof panel_list);
    for(unsigned x=20;x<=24;x++){
        unsigned o=CELL(x,20);cells[o+5]=1;cells[o+1]=cells[o+3]=1;
    }
    cells[CELL(20,20)]=1;cells[CELL(24,20)+2]=1;
    const unsigned first=CELL(21,20)+6,second=CELL(23,20)+6;
    cells[CELL(20,20)+2]=cells[CELL(21,20)]=40;
    if(count==2)cells[CELL(22,20)+2]=cells[CELL(23,20)]=40;
    cur_level=2;InitDoors();avp_doors_bind_maze(cells,W,W);
    avp_doors_bind_level_meta(NULL,0);avp_collision_bind_maze(cells,W,W);
    init(sp,heading,0);x_pos=20*65536+32768;y_pos=20*65536+32768;
    v.map=(AvpMpBotMap){cells,W,W,fullbits,NULL,0,NULL,NULL,0};
    v.player_species=sp/4;v.current_weapon=sp==PT_ALIEN?2:1;v.alien_weapon_valid=sp==PT_ALIEN;
    v.predator_owned=0x1e;v.player_energy=v.max_energy=2000;
    v.observed_world_level=2;v.player_index=67;v.goal=AVP_MP_BOT_HOSTILE;
    v.behavior=2;v.has_target=v.hostile_target=v.target_energy_positive=v.target_is_marine=1;
    v.combat_committed=1;v.target_slot=0;v.deathmatch=1;
    v.target_x=(count==2?24:22)*65536+32768;v.target_y=y_pos;
    avp_bot_contact_update(&contact,2,7,0,v.target_x,v.target_y,1,0);
    avp_mp_bot_lock_acquire(&lock,&contact,0,2,0);
    unsigned arrived=0,uses=0,fire=0,expired=0,fast_align=0;
    for(unsigned tick=1;tick<=85;tick++){
        if(!getenv("AVP_DOOR_BASELINE"))
            avp_mp_bot_lock_door_progress(&lock,1u,2u,s.physical_valid &&
                s.physical_level==2u && s.combat_door_progress,s.combat_door_slot,s.physical_tick,tick);
        avp_bot_contact_update_budget(&contact,2,7,tick,42u<<16,42u<<16,0,0,
            avp_mp_bot_lock_contact_budget(&lock,1u,2u,0u,AVP_BOT_MEMORY_TICKS));
        if(!avp_mp_bot_lock_keep_budget(&lock,&contact,1,2,tick,avp_mp_bot_lock_budget(&lock,1u))){
            expired=tick;break;
        }
        assert(contact.x==v.target_x&&contact.y==v.target_y && lock.last_sight==0u);
        v.tick=tick;v.x=x_pos;v.y=y_pos;v.heading=centre_angle;
        if(hurt && tick%2==0)v.player_energy-=5;
        v.active_door_count=0;
        if(door1.ptr)v.active_door_offsets[v.active_door_count++]=(uint32_t)(door1.ptr-cells);
        if(door2.ptr)v.active_door_offsets[v.active_door_count++]=(uint32_t)(door2.ptr-cells);
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);
        if(c.analog_turn_speed==1.5f){
            assert(sp==PT_PREDATOR && !v.active_door_count &&
                   !(c.actions&((1u<<AVP_MP_USE)|(1u<<AVP_MP_FORWARD)|
                     (1u<<AVP_MP_BACKWARD)|(1u<<AVP_MP_STRAFE_LEFT)|
                     (1u<<AVP_MP_STRAFE_RIGHT))));
            fast_align++;
        }
        uses+=!!(c.actions&(1u<<AVP_MP_USE));
        fire+=!!(c.actions&((1u<<AVP_MP_FIRE)|(1u<<AVP_MP_ALIEN_CLAW)|(1u<<AVP_MP_ALIEN_BITE)|(1u<<AVP_MP_ALIEN_TAIL)));
        apply(&c,sp);
        if(hypot((double)x_pos-v.target_x,(double)y_pos-v.target_y)<32768.){arrived=tick;break;}
    }
    printf("species=%u heading=%u hurt=%u doors=%u arrival=%u expired=%u uses=%u bytes=%u,%u fire=%u credit=%u x=%.3f fast_align=%u\n",sp,heading,hurt,count,arrived,expired,uses,cells[first],cells[second],fire,lock.door_credit,x_pos/65536.,fast_align);fflush(stdout);
    assert(!fire && uses<=count);
    if(arrived)assert(cells[first]==48u && (count==1 || cells[second]==48u));
    return arrived;
}
int main(void){
    unsigned arrivals=0,single=0,predator=0;
    for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=16384)
    for(unsigned hurt=0;hurt<2;hurt++)for(unsigned count=1;count<=2;count++){
        unsigned arrived=!!run(sp,h,hurt,count);arrivals+=arrived;
        if(count==1)single+=arrived;
        if(sp==PT_PREDATOR)predator+=arrived;
    }
    printf("arrivals=%u/32 single=%u/16 predator=%u/16\n",arrivals,single,predator);fflush(stdout);
    if(!getenv("AVP_DOOR_REPORT_ONLY"))assert(arrivals==32u && single==16u && predator==16u);
    return 0;
}
