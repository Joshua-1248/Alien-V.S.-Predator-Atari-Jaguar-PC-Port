/* R638: actual projected MovePlayer, fixture SafePos, live bot commands.
 * Count per-actor contact ticks (native co-op acid costs 3 energy per actor).
 * This deliberately does not simulate the entire multiplayer world. */
#define SafePos fixture_unused_safe_pos
#define main r464_fixture_main
#include "../../pc_video/tests/test_analog_velocity_r464.c"
#undef main
#undef SafePos
#include "local_mp_bot.h"
#include "local_mp_input.h"
#include <math.h>
#include <string.h>
extern void avp_player_host_analog_aim(int,float,float,float);
extern void avp_player_host_aim_options(int,int);
extern void avp_player_host_live_heading(int,u32);
extern s16 max_avel;
#define W 9
static uint8_t cells[W*W*8],flags[256],risk[4096];
static int floor_at(int x,int y){return x>=0&&y>=0&&x<W&&y<W&&cells[8*(y*W+x)+5];}
u8 SafePos(u8 h,s32 px,s32 py,u16 w){(void)h;(void)w;double x=px/65536.0,y=py/65536.0;int cx=(int)floor(x),cy=(int)floor(y);double a=x-cx,b=y-cy;return floor_at(cx,cy)&&(a>=.3125||floor_at(cx-1,cy))&&(a<=.6875||floor_at(cx+1,cy))&&(b>=.3125||floor_at(cx,cy-1))&&(b<=.6875||floor_at(cx,cy+1))?AVP_COLL_SAFE:AVP_COLL_WALL;}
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
static int contact(uint32_t x,uint32_t y,AvpMpBotAcid p){
    return llabs((long long)x-p.x)<=(30u<<9) && llabs((long long)y-p.y)<=(30u<<9);
}

static void add_acid(AvpMpBotObservation *v,double x,double y){
    v->acid[v->acid_count++]=(AvpMpBotAcid){(u32)llround(x*65536),(u32)llround(y*65536)};
}
static unsigned contact_count(const AvpMpBotObservation *v){
    unsigned n=0;for(unsigned j=0;j<v->acid_count;j++)n+=contact(v->x,v->y,v->acid[j]);return n;
}
static int run_case(unsigned variant,int dm,int sp,int heading,unsigned *damage_ticks,unsigned *first_dry,unsigned *arrived){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);
    if(variant==0){for(unsigned y=1;y<=7;y++)for(unsigned x=1;x<=7;x++)cells[8*(y*W+x)+5]=1;}
    else{for(unsigned x=1;x<=7;x++)cells[8*(4*W+x)+5]=1;}
    init(sp,heading*8192,0);avp_player_host_aim_options(0,0);avp_player_host_live_heading(0,0);
    x_pos=(u32)((variant==0?4.5:variant==1?3.2:2.5)*65536);y_pos=(u32)(4.5*65536);
    AvpMpBotState s={0};AvpMpBotObservation v={0};
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    v.player_species=sp/4;v.deathmatch=dm;v.player_index=2;v.player_collision_disabled=1;
    v.player_energy=v.max_energy=1000;v.observed_world_level=4;
    v.target_x=(u32)(6.5*65536);v.target_y=y_pos;v.has_target=1;v.goal=AVP_MP_BOT_SUPPLY;
    if(variant==0){
        add_acid(&v,4.5,4.5);add_acid(&v,4.5,4.5);
        for(unsigned i=0;i<4;i++){
            double a=i*3.14159265358979323846/2.0;
            add_acid(&v,4.5+0.26*cos(a),4.5+0.26*sin(a));
            s.acid_exits[i].x=v.acid[i+2].x;s.acid_exits[i].y=v.acid[i+2].y;s.acid_exits[i].tick=0;
        }
        s.acid_exit_count=4;s.physical_valid=1;s.physical_level=4;s.physical_tick=0;
        s.physical_x=x_pos;s.physical_y=y_pos;
    }else if(variant==1){
        /* Three overlapping patches across the only legal corridor. */
        add_acid(&v,3.1,4.5);add_acid(&v,3.3,4.5);add_acid(&v,3.6,4.5);
        add_acid(&v,3.8,4.5);add_acid(&v,4.05,4.5);
    }else if(variant==2){
        /* Several off-center actors: a single dry side lane really exists. */
        add_acid(&v,3.0,4.68);add_acid(&v,3.25,4.70);add_acid(&v,3.5,4.67);
        add_acid(&v,3.75,4.70);add_acid(&v,4.0,4.68);
    }else{
        /* Puddles on alternating sides, so a greedy lane changes direction. */
        add_acid(&v,3.0,4.68);add_acid(&v,3.35,4.68);add_acid(&v,3.70,4.32);
        add_acid(&v,4.05,4.32);add_acid(&v,4.4,4.68);
    }
    unsigned damage=0,dry=0,arrival=0,stationary=0,max_stall=0;
    for(unsigned t=1;t<=180;t++){
        v.tick=t;v.x=x_pos;v.y=y_pos;v.heading=centre_angle;
        unsigned contacts=contact_count(&v);damage+=contacts;
        if(!contacts && !dry)dry=t;
        if(v.x>=(u32)(6.25*65536) && fabs(v.y/65536.0-4.5)<0.5){arrival=t;break;}
        memset(risk,0,sizeof risk);
        for(unsigned j=0;j<v.acid_count;j++)avp_mp_bot_acid_risk_mark(risk,v.acid[j].x,v.acid[j].y);
        avp_mp_bot_acid_route_memory(&s,&v,risk);
        AvpMpPlayerCommand c;avp_mp_bot_step_precise(&s,&v,0,&c);apply_cmd(&c,sp);
        if(contacts && llabs((long long)x_pos-v.x)<128 && llabs((long long)y_pos-v.y)<128){
            stationary++;if(stationary>max_stall)max_stall=stationary;
        }else stationary=0;
    }
    *damage_ticks=damage;*first_dry=dry;*arrived=arrival;
    printf("case=%u dm=%d species=%d heading=%d damage_ticks=%u dry=%u arrival=%u max_wet_stall=%u final=(%.3f,%.3f)\n",
        variant,dm,sp/4,heading,damage,dry,arrival,max_stall,x_pos/65536.0,y_pos/65536.0);
    /* Open-room trap: must actually escape; corridor variants must reach goal. */
    return (variant==0?(dry && dry<=35u):(arrival!=0u)) && max_stall<=12u;
}
int main(void){
    unsigned pass=0,total=0,damage[4]={0},arrivals[4]={0},dry[4]={0};
    for(unsigned variant=0;variant<4;variant++)for(int dm=0;dm<2;dm++)for(int sp=0;sp<=8;sp+=8)for(int h=0;h<8;h++){
        unsigned d,a,f;pass+=run_case(variant,dm,sp,h,&d,&f,&a);total++;damage[variant]+=d;arrivals[variant]+=!!a;dry[variant]+=!!f;
    }
    for(unsigned i=0;i<4;i++)printf("summary case=%u damage_ticks=%u arrivals=%u dry=%u/32\n",i,damage[i],arrivals[i],dry[i]);
    printf("%u/%u native MovePlayer cluster cases passed\n",pass,total);return pass!=total;
}
