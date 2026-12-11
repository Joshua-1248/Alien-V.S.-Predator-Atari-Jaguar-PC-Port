/* Native movement, walking leader and dry floor fixture. */
/* Dry one-cell choke, distinct destinations, native MovePlayer with synthetic
 * floor/peer collision predicate reused from dense acid stress. */
#define SafePos fixture_unused_safe_pos
#define main r464_fixture_main
#include "../../pc_video/tests/test_analog_velocity_r464.c"
#undef main
#undef SafePos
#include "local_mp_bot.h"
#include "local_mp_input.h"
#include "local_mp_move_guard.h"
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
static void follow(int sp,unsigned collision,unsigned heading){
    memset(cells,0,sizeof cells); memset(risk,0,sizeof risk);
    for(unsigned y=8;y<56;y++)for(unsigned x=4;x<60;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    v.player_species=sp/4;v.player_energy=v.max_energy=1000;v.has_target=1;
    v.goal=AVP_MP_BOT_FOLLOW;v.observed_world_level=2;v.player_index=1;
    v.player_collision_disabled=!collision;
    init(sp,heading,0);x_pos=10*65536+32768;y_pos=32*65536+32768;
    u32 leader=x_pos+(u32)(2.4*65536),leader_y=y_pos;
    unsigned idle=0,stops=0,was_moving=0;double min_gap=99,max_gap=0,variation=0,prev=0;
    for(unsigned t=1;t<=240;t++){
        leader+=1966;
        v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.tick=t;
        v.target_x=leader;v.target_y=leader_y;
        peer_count=0;v.prop_count=0;v.nearby_peer_valid=0;
        if(collision){peer_count=1;peers[0]=(AvpMpBotProp){leader,leader_y,AVP_MP_PEER_CLEARANCE};
            v.props[v.prop_count++]=peers[0];v.nearby_peer_valid=1;v.nearby_peer_index=0;
            v.nearby_peer_x=leader;v.nearby_peer_y=leader_y;v.nearby_peer_heading=0;}
        AvpMpPlayerCommand c;avp_mp_bot_step_precise(&s,&v,0,&c);
        const u32 before=x_pos;apply_cmd(&c,sp);
        const double speed=((double)x_pos-before)/65536.0;
        const double gap=hypot((double)leader-x_pos,(double)leader_y-y_pos)/65536.;
        const unsigned moving=(c.actions&((1u<<AVP_MP_FORWARD)|(1u<<AVP_MP_BACKWARD)|(1u<<AVP_MP_STRAFE_LEFT)|(1u<<AVP_MP_STRAFE_RIGHT)))!=0;
        if(t>40){idle+=!moving;stops+=was_moving&&!moving;variation+=fabs(speed-prev);min_gap=fmin(min_gap,gap);max_gap=fmax(max_gap,gap);}
        prev=speed;was_moving=moving;
    }
    printf("follow species=%d collision=%u heading=%u idle=%u stops=%u variation=%.5f gap=%.3f..%.3f\n",sp,collision,heading,idle,stops,variation,min_gap,max_gap);fflush(stdout);
    assert(min_gap>1.55 && max_gap<3.0);
    if(!getenv("AVP_FOLLOW_REPORT_ONLY"))assert(idle<=5 && stops<=5);
}
int main(void){for(int sp=0;sp<=8;sp+=4)for(unsigned collision=0;collision<2;collision++)for(unsigned heading=0;heading<65536;heading+=32768)follow(sp,collision,heading);puts("12 native follow movement scenarios");return 0;}
