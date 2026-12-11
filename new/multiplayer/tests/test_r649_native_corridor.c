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
typedef struct Actor {
    AvpMpBotState state; AvpMpBotObservation obs;
    u32 x,y,heading; s32 vx,vy; s16 av; int species;
    unsigned arrival;
} Actor;
static unsigned corridor(unsigned count,unsigned seed){
    Actor *a=calloc(count,sizeof(*a));assert(a);
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);
    for(unsigned y=26;y<=38;y++)for(unsigned x=10;x<=29;x++)cells[8*(y*W+x)+5]=1;
    for(unsigned y=26;y<=38;y++)for(unsigned x=35;x<=54;x++)cells[8*(y*W+x)+5]=1;
    for(unsigned x=30;x<35;x++)cells[8*(32*W+x)+5]=1;
    if(seed&4u){
        for(unsigned y=0;y<W;y++)for(unsigned x=y+1;x<W;x++){
            unsigned char t=cells[8*(y*W+x)+5];
            cells[8*(y*W+x)+5]=cells[8*(x*W+y)+5];cells[8*(x*W+y)+5]=t;
        }
    }
    for(unsigned i=0;i<count;i++){
        Actor *p=&a[i];unsigned rank=(seed&1)?count-1-i:i;
        p->x=(u32)((29.5-rank*0.95)*65536);p->y=0x208000;
        p->heading=((seed&2u)?((i*3)&7u):0)*0x20000000u;p->species=(i&1u)?8:0;
        p->obs.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
        p->obs.player_species=p->species/4;p->obs.player_index=i;
        p->obs.player_energy=p->obs.max_energy=1000;p->obs.observed_world_level=4;
        p->obs.has_target=1;p->obs.goal=AVP_MP_BOT_SUPPLY;
        p->obs.target_x=(40+rank%4*2)*65536+32768;
        p->obs.target_y=(28+rank/4*8)*65536+32768;
        if(seed&4u){
            u32 tmp=p->x;p->x=p->y;p->y=tmp;
            tmp=p->obs.target_x;p->obs.target_x=p->obs.target_y;p->obs.target_y=tmp;
            p->heading=0xc0000000u-p->heading;
        }
    }
    unsigned arrivals=0,collisions=0,last=0;
    for(unsigned tick=1;tick<=360 && arrivals<count;tick++){
        for(unsigned i=0;i<count;i++){
            unsigned k=(seed&2)?count-1-i:i;Actor *p=&a[k];AvpMpBotObservation *v=&p->obs;
            if(p->arrival)continue;
            v->tick=tick;v->x=p->x;v->y=p->y;v->heading=p->heading;
            if((p->x>>16)==(v->target_x>>16)&&(p->y>>16)==(v->target_y>>16)){p->arrival=tick;arrivals++;last=tick;continue;}
            peer_count=0;v->prop_count=0;v->nearby_peer_valid=0;double nearest=3.;
            for(unsigned j=0;j<count;j++)if(j!=k){Actor *q=&a[j];peers[peer_count++]=(AvpMpBotProp){q->x,q->y,AVP_MP_PEER_CLEARANCE};
                double d=hypot((double)p->x-q->x,(double)p->y-q->y)/65536.;
                if(d<3.)v->props[v->prop_count++]=peers[peer_count-1];
                if(d<nearest){nearest=d;v->nearby_peer_valid=1;v->nearby_peer_index=j;v->nearby_peer_x=q->x;v->nearby_peer_y=q->y;v->nearby_peer_heading=q->heading;}}
            AvpMpPlayerCommand c;avp_mp_bot_step_precise(&p->state,v,0,&c);
            init(p->species,p->heading>>16,0);avp_player_host_aim_options(0,0);avp_player_host_live_heading(0,0);
            x_pos=p->x;y_pos=p->y;centre_angle=p->heading;x_vel=p->vx;y_vel=p->vy;ang_vel=p->av;
            apply_cmd(&c,p->species);p->x=x_pos;p->y=y_pos;p->heading=centre_angle;p->vx=x_vel;p->vy=y_vel;p->av=ang_vel;
            for(unsigned j=0;j<count;j++)if(j!=k && llabs((long long)p->x-a[j].x)<AVP_MP_PEER_CLEARANCE && llabs((long long)p->y-a[j].y)<AVP_MP_PEER_CLEARANCE)collisions++;
        }
    }
    printf("corridor actors=%u seed=%u arrivals=%u last=%u collisions=%u\n",count,seed,arrivals,last,collisions);
    for(unsigned i=0;i<count;i++)if(!a[i].arrival)printf("  stuck %u %.3f %.3f\n",i,a[i].x/65536.,a[i].y/65536.);
    assert(!collisions && arrivals==count);
    /* The old index-based retreat delays aligned followers at both
     * horizontal and vertical corridor entrances. Allow a small timing
     * tolerance while rejecting the measured R648 results. */
    if(count==8 && seed==0)assert(last<=262u);
    if(count==8 && seed==4)assert(last<=250u);
    free(a);return arrivals;
}
int main(void){unsigned total=0,arrived=0;for(unsigned n=4;n<=8;n*=2)for(unsigned seed=0;seed<8;seed++){total+=n;arrived+=corridor(n,seed);}printf("corridor arrivals %u/%u\n",arrived,total);return arrived!=total;}
