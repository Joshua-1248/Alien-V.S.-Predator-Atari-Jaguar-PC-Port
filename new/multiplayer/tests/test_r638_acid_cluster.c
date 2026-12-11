/* Direct tests of the private R638 geometry and command policy. Link the
 * remaining unchanged multiplayer support from avp_local_multiplayer.
 * No world actor movement or damage is changed by the planner. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include "../local_mp_bot.c"
#define W 9u
static uint8_t cells[W*W*8],flags[256],risk[4096];
static uint32_t fixed(double x){return (uint32_t)llround(x*65536.0);}
static void floor_at(unsigned x,unsigned y){cells[8*(y*W+x)+5]=1;}
static void acid(AvpMpBotObservation *v,double x,double y){
    v->acid[v->acid_count++]=(AvpMpBotAcid){fixed(x),fixed(y)};
    avp_mp_bot_acid_risk_mark(risk,fixed(x),fixed(y));
}
static void setup(AvpMpBotObservation *v,int open){
    memset(v,0,sizeof(*v));memset(cells,0,sizeof(cells));memset(risk,0,sizeof(risk));
    if(open)for(unsigned y=1;y<W-1;y++)for(unsigned x=1;x<W-1;x++)floor_at(x,y);
    v->map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    v->x=fixed(4.5);v->y=fixed(4.5);v->player_energy=v->max_energy=1000;
    v->player_species=AVP_MP_MARINE;v->player_collision_disabled=1;
}
int main(void){
    AvpMpBotObservation v;AvpMpBotRoute route;AvpMpBotState s;AvpMpPlayerCommand c;
    setup(&v,1);acid(&v,4.5,4.5);
    unsigned one=bot_cluster_cost(&v,4.0,4.5,5.0,4.5,BOT_ACID_CONTACT);
    unsigned old=bot_acid_hits(&v,4.0,4.5,5.0,4.5);
    acid(&v,4.5,4.5);acid(&v,4.5,4.5);
    assert(bot_cluster_cost(&v,4.0,4.5,5.0,4.5,BOT_ACID_CONTACT)==one*3u);
    assert(bot_acid_hits(&v,4.0,4.5,5.0,4.5)==old);
    assert(risk[4u*64u+4u]==5u && bot_cluster_contacts(&v,4.5,4.5)==3u);
    assert(!bot_cluster_cost(&v,4.0,4.5+BOT_ACID_CONTACT+0.00001,5.0,4.5+BOT_ACID_CONTACT+0.00001,BOT_ACID_CONTACT));
    assert(bot_cluster_cost(&v,4.0,4.5+BOT_ACID_CONTACT,5.0,4.5+BOT_ACID_CONTACT,BOT_ACID_CONTACT)==3u*one);
    /* Use an intentionally placed corner at t=0.25. */
    setup(&v,1);acid(&v,4.5,4.5);acid(&v,7.5,7.5);
    const double r=BOT_ACID_CONTACT;
    const double ax=4.5-r-0.25,ay=4.5+r-0.26;
    assert(!bot_acid_hits_margin(&v,ax,ay,ax+1.0,ay+1.0,r));
    assert(bot_cluster_cost(&v,ax,ay,ax+1.0,ay+1.0,r)>0u);
    /* Route around stacked puddles even when both available branches
     * have exactly the same number of marked tiles and equal distance. */
    for(unsigned side=0;side<2;side++){
        setup(&v,0);
        for(unsigned x=1;x<=7;x++){floor_at(x,2);floor_at(x,6);}
        for(unsigned y=2;y<=6;y++){floor_at(1,y);floor_at(7,y);}
        const double dense=side?6.5:2.5,light=side?2.5:6.5;
        acid(&v,4.5,dense);acid(&v,4.5,dense);acid(&v,4.5,dense);acid(&v,4.5,light);
        assert(avp_mp_bot_route(&v.map,1,4,7,4,&route));
        assert(route.next_x==1 && route.next_y==(side?3u:5u));
        risk[(unsigned)light*64u+4u]=3u;
        assert(avp_mp_bot_route(&v.map,1,4,7,4,&route));
        assert(route.next_y==(side?5u:3u));
    }
    setup(&v,1);for(unsigned i=0;i<300;i++)acid(&v,4.5,4.5);
    assert(risk[4*64+4]==255u && bot_cluster_contacts(&v,4.5,4.5)==300u);
    /* No dry direction exists within the return guard horizon. Four
     * surrounding remembered puddles overlap our central pair's edges. */
    unsigned escapes=0;
    for(unsigned heading=0;heading<8;heading++){
        setup(&v,1);memset(&s,0,sizeof(s));memset(&c,0,sizeof(c));
        acid(&v,4.5,4.5);acid(&v,4.5,4.5);
        for(unsigned i=0;i<4;i++){
            const double a=i*BOT_PI/2.0;
            acid(&v,4.5+0.26*cos(a),4.5+0.26*sin(a));
            s.acid_exits[i].x=v.acid[i+2].x;s.acid_exits[i].y=v.acid[i+2].y;
        }
        s.acid_exit_count=4;v.heading=heading*0x20000000u;
        c.actions=c.digital_actions=1u<<AVP_MP_FORWARD;
        bot_acid_guard_command(&s,&v,&c);
        assert(s.acid_return_blocks==1u && (c.analog_axis_mask&3u)==3u);
        assert(hypot(c.analog_forward,c.analog_strafe)>0.6);
        const double a=v.heading*(2*BOT_PI/4294967296.0),fx=cos(a),fy=-sin(a);
        const double dx=c.analog_forward*fx-c.analog_strafe*fy,dy=c.analog_forward*fy+c.analog_strafe*fx;
        assert(bot_cluster_contacts(&v,4.5+dx*(0.45/0.65),4.5+dy*(0.45/0.65))==0u);
        memset(&c,0,sizeof(c));bot_cluster_idle_escape(&s,&v,&c);
        assert(hypot(c.analog_forward,c.analog_strafe)>0.6);
        memset(&c,0,sizeof(c));v.player_species=AVP_MP_ALIEN;bot_cluster_idle_escape(&s,&v,&c);
        assert(!c.actions && !c.analog_axis_mask);
        v.player_species=AVP_MP_MARINE;v.facehugged=1;bot_cluster_idle_escape(&s,&v,&c);
        assert(!c.actions && !c.analog_axis_mask);
        escapes++;
    }
    /* Geometry must remain authoritative even when all routes are bad. */
    setup(&v,0);floor_at(4,4);acid(&v,4.5,4.5);acid(&v,4.5,4.5);
    double ux,uy;assert(bot_cluster_guard_escape(&v,1,0,&ux,&uy));
    assert(bot_short_lane_clear(&v.map,4.5,4.5,4.5+ux*.12,4.5+uy*.12));
    printf("PASS: exact grazing and additive exposure, 2 stacked-route choices + choke exclusions, 300-actor saturation, %u trapped heading escapes and immunity/interaction exclusions\n",escapes);
    return 0;
}
