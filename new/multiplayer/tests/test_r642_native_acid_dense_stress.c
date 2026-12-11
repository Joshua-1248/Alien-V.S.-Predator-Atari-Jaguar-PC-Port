/* R645 regression (formerly R642 exploratory stress): all bots occupy a single open room, with
 * initial acid observations around each actor. Default: no damage.
 * --damage N seed percent: diagnostic damage simulation.
 * --damage-regression: bounded 30% health regression with 4/16 actors.
 * --damage-large-regression: same model, two 64-actor scenarios. */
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
static int contact(uint32_t x,uint32_t y,AvpMpBotAcid p){
    return llabs((long long)x-p.x)<=(30u<<9) && llabs((long long)y-p.y)<=(30u<<9);
}

static void add_acid(AvpMpBotObservation *v,double x,double y){
    v->acid[v->acid_count++]=(AvpMpBotAcid){(u32)llround(x*65536),(u32)llround(y*65536)};
}
static unsigned contact_count(const AvpMpBotObservation *v){
    unsigned n=0;for(unsigned j=0;j<v->acid_count;j++)n+=contact(v->x,v->y,v->acid[j]);return n;
}
typedef struct Actor {
    AvpMpBotState state; AvpMpBotObservation obs;
    u32 x,y,heading; s32 vx,vy; s16 av; int species;
    unsigned dry,arrival,contacts;
} Actor;
static unsigned run(unsigned count,unsigned seed,unsigned health_pct,int require_survival){
    Actor *a=calloc(count,sizeof(*a));assert(a);
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);
    for(unsigned y=1;y<W-1;y++)for(unsigned x=1;x<W-1;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotObservation *layout=calloc(1,sizeof(*layout));assert(layout);
    for(unsigned k=0;k<count;k++){
        Actor *p=&a[k];unsigned side=(unsigned)sqrt(count),col=k%side,row=k/side;
        double cx=32.5,cy=32.5;
        double dx=col-(side-1)*.5,dy=row-(side-1)*.5;
        double x=cx+dx*.69,y=cy+dy*.69;
        double len=hypot(dx,dy);dx/=len;dy/=len;
        p->x=(u32)llround(x*65536);p->y=(u32)llround(y*65536);
        p->heading=((k*3+seed)&7u)*0x20000000u;p->species=(k&1u)?8:0;
        p->obs.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
        p->obs.player_species=p->species/4;p->obs.deathmatch=seed&1u;
        p->obs.player_index=k;p->obs.max_energy=health_pct && p->species==8?3000:1000;
        p->obs.player_energy=health_pct?p->obs.max_energy*(int)health_pct/100:p->obs.max_energy;
        p->obs.observed_world_level=4;p->obs.has_target=1;p->obs.goal=AVP_MP_BOT_SUPPLY;
        p->obs.target_x=(u32)llround((cx+dx*(side+3))*65536);p->obs.target_y=(u32)llround((cy+dy*(side+3))*65536);
        add_acid(layout,x,y);add_acid(layout,x,y);
        for(unsigned j=0;j<4;j++){
            double ang=(j*.5+(.04*(k%3)))*3.14159265358979323846;
            add_acid(layout,x+.26*cos(ang),y+.26*sin(ang));
            p->state.acid_exits[j].x=layout->acid[layout->acid_count-1].x;
            p->state.acid_exits[j].y=layout->acid[layout->acid_count-1].y;
        }
        p->state.acid_exit_count=4;p->state.physical_valid=1;p->state.physical_level=4;
        p->state.physical_x=p->x;p->state.physical_y=p->y;
    }
    assert(layout->acid_count==6*count);
    unsigned arrivals=0,collisions=0,deaths=0,damage=0;
    uint8_t base_risk[4096]={0};
    for(unsigned j=0;j<layout->acid_count;j++)avp_mp_bot_acid_risk_mark(base_risk,layout->acid[j].x,layout->acid[j].y);
    for(unsigned k=0;k<count;k++){a[k].obs.acid_count=layout->acid_count;memcpy(a[k].obs.acid,layout->acid,layout->acid_count*sizeof(layout->acid[0]));}
    for(unsigned tick=1;tick<=240 && arrivals+deaths<count;tick++){
        for(unsigned i=0;i<count;i++){
            unsigned k=(seed&1u)?count-1-i:i;Actor *p=&a[k];AvpMpBotObservation *v=&p->obs;
            if(p->arrival || v->player_energy<=0)continue;
            v->tick=tick;v->x=p->x;v->y=p->y;v->heading=p->heading;
            memcpy(risk,base_risk,sizeof risk);
            unsigned n=contact_count(v);p->contacts+=n;if(!n&&!p->dry)p->dry=tick;
            /* Synthetic one AMP damage invocation per movement tick; native
             * square range and three energy per puddle, no respawns. */
            if(health_pct && n){unsigned loss=3u*n;
                if(loss>=(unsigned)v->player_energy){damage+=(unsigned)v->player_energy;v->player_energy=0;deaths++;printf("death actor=%u tick=%u first_dry=%u x=%08x y=%08x\n",k,tick,p->dry,p->x,p->y);continue;}
                v->player_energy-=(int)loss;damage+=loss;
            }
            if((p->x>>16)==(v->target_x>>16) && (p->y>>16)==(v->target_y>>16)){
                p->arrival=tick;arrivals++;continue;
            }
            peer_count=0;v->prop_count=0;v->nearby_peer_valid=0;
            double nearest=3.0;
            for(unsigned j=0;j<count;j++)if(j!=k && a[j].obs.player_energy>0){
                Actor *q=&a[j];peers[peer_count++]=(AvpMpBotProp){q->x,q->y,AVP_MP_PEER_CLEARANCE};
                double d=hypot((double)p->x-q->x,(double)p->y-q->y)/65536.;
                if(d<3.)v->props[v->prop_count++]=peers[peer_count-1];
                if(d<nearest){nearest=d;v->nearby_peer_valid=1;v->nearby_peer_index=j;v->nearby_peer_x=q->x;v->nearby_peer_y=q->y;}
            }
            avp_mp_bot_acid_route_memory(&p->state,v,risk);
            AvpMpPlayerCommand c;avp_mp_bot_step_precise(&p->state,v,0,&c);
            if(getenv("AVP_DAMAGE_TRACE") && health_pct && (n || p->dry==tick))fprintf(stderr,"actor=%u tick=%u hp=%d contacts=%u wet=%u rescue=%u x=%08x y=%08x forward=%f strafe=%f peers=%u\n",k,tick,v->player_energy,n,p->state.acid_wet_ticks,p->state.acid_rescue_valid,p->x,p->y,c.analog_forward,c.analog_strafe,v->prop_count);
            init(p->species,p->heading>>16,0);avp_player_host_aim_options(0,0);avp_player_host_live_heading(0,0);
            x_pos=p->x;y_pos=p->y;centre_angle=p->heading;x_vel=p->vx;y_vel=p->vy;ang_vel=p->av;
            apply_cmd(&c,p->species);p->x=x_pos;p->y=y_pos;p->heading=centre_angle;p->vx=x_vel;p->vy=y_vel;p->av=ang_vel;
            for(unsigned j=0;j<count;j++)if(j!=k && a[j].obs.player_energy>0 && llabs((long long)p->x-a[j].x)<AVP_MP_PEER_CLEARANCE && llabs((long long)p->y-a[j].y)<AVP_MP_PEER_CLEARANCE)collisions++;
        }
    }
    unsigned escaped=0,hits=0,maxdry=0;
    for(unsigned k=0;k<count;k++){escaped+=!!a[k].dry;hits+=a[k].contacts;if(a[k].dry>maxdry)maxdry=a[k].dry;}
    printf("actors=%u seed=%u acid=%u escaped=%u arrived=%u contacts=%u last_dry=%u collisions=%u\n",count,seed,layout->acid_count,escaped,arrivals,hits,maxdry,collisions);
    /* Distinguish first escape from the final dry state and report shared
     * goal occupancy as a diagnostic, not proof the goal is impossible. */
    unsigned final_wet=0,unarrived_shared=0,unarrived_near=0;
    for(unsigned k=0;k<count;k++){
        Actor *p=&a[k];
        for(unsigned j=0;j<layout->acid_count;j++)if(contact(p->x,p->y,layout->acid[j])){final_wet++;break;}
        if(p->arrival)continue;
        if(hypot((double)p->x-p->obs.target_x,(double)p->y-p->obs.target_y)<=2.5*65536.)unarrived_near++;
        for(unsigned j=0;j<count;j++)if(a[j].arrival &&
            (a[j].x>>16)==(p->obs.target_x>>16) && (a[j].y>>16)==(p->obs.target_y>>16)){
            unarrived_shared++;break;
        }
    }
    printf("final_wet=%u unarrived_goal_occupied=%u unarrived_near_goal=%u\n",
           final_wet,unarrived_shared,unarrived_near);
    assert(collisions==0);
    if(health_pct){unsigned live_dry=0,remaining=0;
        for(unsigned k=0;k<count;k++)if(a[k].obs.player_energy>0){
            unsigned wet=0;for(unsigned j=0;j<layout->acid_count;j++)wet|=contact(a[k].x,a[k].y,layout->acid[j]);
            live_dry+=!wet;remaining+=(unsigned)a[k].obs.player_energy;
        }
        printf("damage benchmark: health=%u%% alive=%u/%u live_dry=%u arrivals=%u damage=%u remaining=%u deaths=%u\n",health_pct,count-deaths,count,live_dry,arrivals,damage,remaining,deaths);
        assert(arrivals<=count-deaths);
        assert(remaining+damage==count*20u*health_pct);
        if(require_survival){assert(!deaths && live_dry==count);assert(arrivals>=(count==4?4u:count==16?15u:seed==0?35u:43u));}
        free(layout);free(a);return count-deaths;
    }
    /* R647: earlier prolonged recovery must bound first escape latency and
     * total observed contact without sacrificing the previous arrivals. */
    if(count==64){assert(final_wet==0u);assert(maxdry<=54u);assert(hits<=(seed==0?3224u:2982u));}
    /* Do not trade escape improvements for fewer arrivals. */
    assert(arrivals >= (count==4?4u:count==16?16u:seed==0?54u:50u));
    free(layout);free(a);return escaped;
}
int main(int argc,char **argv){
    if(argc==5 && !strcmp(argv[1],"--damage")){
        unsigned n=(unsigned)strtoul(argv[2],NULL,10),seed=(unsigned)strtoul(argv[3],NULL,10),hp=(unsigned)strtoul(argv[4],NULL,10);
        if((n!=4 && n!=16 && n!=64)||seed>1||hp<1||hp>100)return 2;
        run(n,seed,hp,0);return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--damage-regression")){
        for(unsigned n=4;n<=16;n*=4)for(unsigned seed=0;seed<2;seed++)run(n,seed,30,1);
        return 0;
    }
    if(argc==2 && !strcmp(argv[1],"--damage-large-regression")){
        for(unsigned seed=0;seed<2;seed++)run(64,seed,30,1);
        return 0;
    }
    if(argc!=1)return 2;
    unsigned escaped=0,total=0;
    for(unsigned n=4;n<=64;n*=4)for(unsigned seed=0;seed<2;seed++){
        escaped+=run(n,seed,0,0);total+=n;
    }
    printf("dense stress: %u/%u actors escaped; arrivals reported separately\n",escaped,total);
    return escaped!=total;
}
