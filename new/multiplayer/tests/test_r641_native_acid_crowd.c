/* R641: source-cell arrival for native supply objectives (Collectables).
 * Two moving bot planners, sequential projected native MovePlayer calls.
 * Isolated open room and collision fixture; no simulated health damage.
 * Preserve each actor's position, heading and native velocity between ticks. */
#define AVP_REUSE_NATIVE_PEER_FIXTURE 1
#include "test_r639_native_acid_peers.c"
#undef AVP_REUSE_NATIVE_PEER_FIXTURE
#include "local_mp_move_guard.h"

typedef struct CrowdActor {
    AvpMpBotState state;
    AvpMpBotObservation obs;
    uint32_t x,y,heading;
    s32 vx,vy;
    s16 av;
    int species;
    unsigned first_dry,contacts,arrival;
} CrowdActor;

static int run_crowd(unsigned variant,int dm,int sp,unsigned h,unsigned *hits,unsigned *escaped,unsigned *arrived){
    CrowdActor a[2]={0};
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);
    for(unsigned y=1;y<=7;y++)for(unsigned x=1;x<=7;x++)cells[8*(y*W+x)+5]=1;
    const double gap=variant==0?.63:.85;
    const double axis=(variant>=2?3.14159265358979323846/2.0:0.0),dx=cos(axis),dy=sin(axis);
    for(unsigned k=0;k<2;k++){
        CrowdActor *p=&a[k];AvpMpBotObservation *v=&p->obs;AvpMpBotState *s=&p->state;
        const double side=k?1.0:-1.0,xx=4.5+side*gap*.5*dx,yy=4.5+side*gap*.5*dy;
        p->x=(u32)llround(xx*65536);p->y=(u32)llround(yy*65536);p->heading=((h+4u*k)&7u)*0x20000000u;
        p->species=k?8-sp:sp;
        v->map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
        v->player_species=p->species/4;v->deathmatch=dm;v->player_index=k+1;v->player_collision_disabled=0;
        v->player_energy=v->max_energy=1000;v->observed_world_level=4;v->has_target=1;v->goal=AVP_MP_BOT_SUPPLY;
        v->target_x=(u32)llround((4.5+side*2.0*dx)*65536);v->target_y=(u32)llround((4.5+side*2.0*dy)*65536);
        /* Both bots observe the same 12 puddles. Two central and four surrounding
         * per actor; initial memory models bots trapped after earlier crossings. */
        for(unsigned j=0;j<2;j++){
            const double sg=j?1.0:-1.0,cx=4.5+sg*gap*.5*dx,cy=4.5+sg*gap*.5*dy;
            add_acid(v,cx,cy);add_acid(v,cx,cy);
            for(unsigned i=0;i<4;i++){
                const double ang=i*3.14159265358979323846/2.0;
                add_acid(v,cx+.26*cos(ang),cy+.26*sin(ang));
                if(j==k){s->acid_exits[i].x=v->acid[v->acid_count-1].x;s->acid_exits[i].y=v->acid[v->acid_count-1].y;}
            }
        }
        s->acid_exit_count=4;s->physical_valid=1;s->physical_level=4;s->physical_tick=0;
        s->physical_x=p->x;s->physical_y=p->y;
    }
    for(unsigned tick=1;tick<=240;tick++){
        for(unsigned i=0;i<2;i++){
            const unsigned k=(i+(variant&1u))&1u;CrowdActor *p=&a[k],*q=&a[k^1u];AvpMpBotObservation *v=&p->obs;
            v->tick=tick;v->x=p->x;v->y=p->y;v->heading=p->heading;
            unsigned n=contact_count(v);p->contacts+=n;if(!n && !p->first_dry)p->first_dry=tick;
            if(!p->arrival && (p->x>>16)==(v->target_x>>16) && (p->y>>16)==(v->target_y>>16))p->arrival=tick;
            if(p->arrival)continue;
            peer_count=1;peers[0]=(AvpMpBotProp){q->x,q->y,AVP_MP_PEER_CLEARANCE};
            v->prop_count=1;v->props[0]=peers[0];v->nearby_peer_index=(k^1u)+1;
            v->nearby_peer_x=q->x;v->nearby_peer_y=q->y;v->nearby_peer_valid=hypot((double)p->x-q->x,(double)p->y-q->y)<3.0*65536.0;
            memset(risk,0,sizeof risk);for(unsigned j=0;j<v->acid_count;j++)avp_mp_bot_acid_risk_mark(risk,v->acid[j].x,v->acid[j].y);
            avp_mp_bot_acid_route_memory(&p->state,v,risk);
            AvpMpPlayerCommand c;avp_mp_bot_step_precise(&p->state,v,0,&c);
            init(p->species,p->heading>>16,0);avp_player_host_aim_options(0,0);avp_player_host_live_heading(0,0);
            x_pos=p->x;y_pos=p->y;centre_angle=p->heading;x_vel=p->vx;y_vel=p->vy;ang_vel=p->av;
            apply_cmd(&c,p->species);p->x=x_pos;p->y=y_pos;p->heading=centre_angle;p->vx=x_vel;p->vy=y_vel;p->av=ang_vel;
            if(llabs((long long)p->x-q->x)<AVP_MP_PEER_CLEARANCE && llabs((long long)p->y-q->y)<AVP_MP_PEER_CLEARANCE){fprintf(stderr,"collision variant=%u heading=%u tick=%u\n",variant,h,tick);return 0;}
        }
        if(a[0].arrival && a[1].arrival)break;
    }
    *hits=a[0].contacts+a[1].contacts;*escaped=!!a[0].first_dry+!!a[1].first_dry;*arrived=!!a[0].arrival+!!a[1].arrival;
    printf("variant=%u dm=%d sp=%d heading=%u first_dry=%u,%u arrival=%u,%u contact_ticks=%u\n",variant,dm,sp,h,a[0].first_dry,a[1].first_dry,a[0].arrival,a[1].arrival,*hits);
    return *escaped==2 && a[0].first_dry<=50 && a[1].first_dry<=50;
}
int main(void){
    unsigned pass=0,total=0,full_arrivals=0;
    for(unsigned v=0;v<4;v++){
        unsigned hits=0,escape=0,arrival=0,n=0,full=0;
        for(int dm=0;dm<2;dm++)for(int sp=0;sp<=8;sp+=8)for(unsigned h=0;h<8;h++){
            unsigned d=0,e=0,a=0;n+=run_crowd(v,dm,sp,h,&d,&e,&a);hits+=d;escape+=e;arrival+=a;full+=(a==2);
        }
        pass+=n;full_arrivals+=full;total+=32;printf("summary variant=%u escape_cases=%u/32 full_arrival_cases=%u/32 escaped=%u/64 arrived=%u/64 contact_ticks=%u\n",v,n,full,escape,arrival,hits);
        if(full!=32)return 1;
    }
    printf("%u/%u two-bot escape cases passed; %u/%u full arrival cases\n",pass,total,full_arrivals,total);return pass!=total;
}
