/* Test private planner policy through actual R639/R640 guard commands. */
#define main r638_fixture_main
#include "test_r638_acid_cluster.c"
#undef main
/* Direct exercise of the production prolonged-contact command. Four
 * observed distant solids qualify as a crowd but leave a dry route. */
static void health_rescue_fixture(AvpMpBotObservation *v,AvpMpBotState *s,
                                  AvpMpPlayerCommand *c,int energy,int cap,unsigned species,unsigned tick)
{
    setup(v,1);memset(s,0,sizeof *s);memset(c,0,sizeof *c);
    v->player_energy=energy;v->max_energy=cap;v->player_species=species;
    v->player_collision_disabled=0;
    acid(v,4.5,4.5);acid(v,4.5,4.5);
    for(unsigned j=0;j<4;j++)v->props[j]=(AvpMpBotProp){fixed(2.0+(j&1u)*5.0),fixed(2.0+(j>>1)*5.0),fixed(.12)};
    v->prop_count=4;s->acid_wet_ticks=tick;s->acid_contact_count=2;
    c->actions=c->digital_actions=1u<<AVP_MP_FIRE;
}
static void health_rescue_tests(void)
{
    AvpMpBotObservation v;AvpMpBotState s;AvpMpPlayerCommand c;
    const int energies[]={1000,601,600,301,300,1,0,100};
    const unsigned waits[]={48,48,32,32,8,8,1001,48};
    unsigned cases=0;
    for(unsigned dm=0;dm<2;dm++)for(unsigned sp=0;sp<2;sp++)for(unsigned i=0;i<8;i++)
      for(unsigned heading=0;heading<8;heading++)for(unsigned t=0;t<2;t++){
        const unsigned tick=waits[i]-1u+t;
        health_rescue_fixture(&v,&s,&c,energies[i],i==7?0:1000,sp?AVP_MP_PREDATOR:AVP_MP_MARINE,tick);
        v.deathmatch=dm;v.heading=heading*0x20000000u;
        bot_cluster_prolonged_escape(&s,&v,&c);
        const int expected=energies[i]>0 && tick>=waits[i];
        assert(!!s.acid_rescue_valid==expected);
        assert((hypot(c.analog_forward,c.analog_strafe)>.6)==expected);
        assert(c.actions&(1u<<AVP_MP_FIRE));
        if(expected){assert(bot_cluster_contacts(&v,s.acid_rescue_x,s.acid_rescue_y)==0);}
        cases++;
      }
    /* Escapes never override special native transitions or unsafe geometry. */
    for(unsigned i=0;i<9;i++){
        health_rescue_fixture(&v,&s,&c,1,1000,AVP_MP_MARINE,48);
        switch(i){case 0:v.player_species=AVP_MP_ALIEN;break;case 1:v.facehugged=1;break;
        case 2:v.evacuation_active=1;break;case 3:v.airlock_pressure=1;break;
        case 4:v.lift_wait=1;break;case 5:s.objective_wait=1;break;
        case 6:c.actions|=1u<<AVP_MP_USE;break;case 7:v.prop_saturated=1;break;
        case 8:s.acid_contact_count=0;break;}
        bot_cluster_prolonged_escape(&s,&v,&c);assert(!s.acid_rescue_valid && !c.analog_axis_mask);
    }
    health_rescue_fixture(&v,&s,&c,300,1000,AVP_MP_MARINE,8);
    bot_cluster_prolonged_escape(&s,&v,&c);assert(s.acid_rescue_valid);
    v.player_energy=1000;s.acid_wet_ticks=9;
    bot_cluster_prolonged_escape(&s,&v,&c);assert(s.acid_rescue_valid);
    printf("health-sensitive escape: %u threshold/heading/mode cases, 9 exclusions, 1 committed escape\n",cases);
}
static void health_route_tests(void)
{
    AvpMpBotObservation v;AvpMpBotRoute route;
    unsigned cases=0;
    /* Short route brushes a puddle; longer authored route is dry. */
    for(unsigned sp=0;sp<3;sp++)for(unsigned dm=0;dm<2;dm++){
        setup(&v,0);v.player_species=sp;v.deathmatch=dm;
        for(unsigned x=1;x<=7;x++){floor_at(x,1);floor_at(x,4);}
        for(unsigned y=1;y<=4;y++){floor_at(1,y);floor_at(7,y);}
        risk[4*64+4]=1u;
        const int energies[]={1000,601,600,301,300,1,0};
        for(unsigned i=0;i<7;i++){
            v.player_energy=energies[i];unsigned weight=bot_objective_acid_weight(&v);
            assert(bot_route_weighted(&v.map,1,4,7,4,&route,weight));
            assert(route.next_x==(sp!=AVP_MP_ALIEN && i>=2 && i<=5?1u:2u));
            assert(route.next_y==(sp!=AVP_MP_ALIEN && i>=2 && i<=5?3u:4u));
            cases++;
        }
        /* The only viable path stays usable even at critical health. */
        cells[8*(1*W+4)+5]=0;v.player_energy=1;
        assert(bot_route_weighted(&v.map,1,4,7,4,&route,bot_objective_acid_weight(&v)));
        assert(route.next_x==2 && route.next_y==4);
        risk[4*64+4]=3u;
        assert(!bot_route_weighted(&v.map,1,4,7,4,&route,bot_objective_acid_weight(&v)));
    }
    printf("health-weighted objective route: %u cases, 6 unavoidable paths, 6 blocked chokes\n",cases);
}
int main(void){
    health_rescue_tests();
    health_route_tests();
    AvpMpBotObservation v;AvpMpBotState s;AvpMpPlayerCommand c;
    unsigned passed=0,total=0;
    for(unsigned quadrant=0;quadrant<4;quadrant++)for(unsigned heading=0;heading<8;heading++){
        const double a=quadrant*BOT_PI/2,dx=cos(a),dy=sin(a);
        setup(&v,1);memset(&s,0,sizeof s);memset(&c,0,sizeof c);
        v.x=fixed(4.5+dx*.35);v.y=fixed(4.5+dy*.35);
        acid(&v,4.5,4.5);acid(&v,4.5,4.5);
        s.acid_exit_count=1;s.acid_exits[0].x=v.acid[0].x;s.acid_exits[0].y=v.acid[0].y;
        v.player_collision_disabled=0;v.nearby_peer_valid=1;
        v.nearby_peer_x=fixed(v.x/65536.0+dy*.85);v.nearby_peer_y=fixed(v.y/65536.0-dx*.85);
        v.props[0]=(AvpMpBotProp){v.nearby_peer_x,v.nearby_peer_y,AVP_MP_PEER_CLEARANCE};v.prop_count=1;
        v.heading=heading*0x20000000u;
        double h=v.heading*(2*BOT_PI/4294967296.0),fx=cos(h),fy=-sin(h);
        c.analog_axis_mask=3;c.analog_forward=(float)(-dx*fx-dy*fy);c.analog_strafe=(float)(dx*fy-dy*fx);
        bot_acid_guard_command(&s,&v,&c);total++;
        double ux=c.analog_forward*fx-c.analog_strafe*fy,uy=c.analog_forward*fy+c.analog_strafe*fx,len=hypot(ux,uy);
        if(len>.6 && !bot_cluster_cost(&v,v.x/65536.0,v.y/65536.0,v.x/65536.0+.45*ux/len,v.y/65536.0+.45*uy/len,BOT_ACID_CONTACT) && bot_cluster_peer_clear(&v,ux/len,uy/len,.45))passed++;
        /* An incomplete solid list must still fail closed. */
        v.prop_saturated=1;memset(&c,0,sizeof c);c.analog_axis_mask=3;
        c.analog_forward=(float)(-dx*fx-dy*fy);c.analog_strafe=(float)(dx*fy-dy*fx);
        bot_acid_guard_command(&s,&v,&c);assert(hypot(c.analog_forward,c.analog_strafe)<1e-6);
    }
    printf("dry guard with peer: %u/%u legal escape commands\n",passed,total);
    setup(&v,1);acid(&v,4.5,4.5);acid(&v,4.5,4.5);
    v.player_collision_disabled=0;v.nearby_peer_valid=1;
    v.nearby_peer_x=fixed(5.13);v.nearby_peer_y=fixed(4.5);
    v.props[0]=(AvpMpBotProp){v.nearby_peer_x,v.nearby_peer_y,AVP_MP_PEER_CLEARANCE};v.prop_count=1;
    const int retreat=bot_cluster_peer_clear(&v,-1,0,.45),approach=bot_cluster_peer_clear(&v,1,0,.12);
    printf("inside safety padding, outside native peer square: retreat=%d approach=%d\n",retreat,approach);
    assert(!approach);
    v.nearby_peer_x=fixed(5.10);v.props[0].x=v.nearby_peer_x;
    assert(!bot_cluster_peer_clear(&v,-1,0,.45)); /* real overlap still fails closed */

    /* Fill exit memory with distinct live actors just crossed in one tick.
     * The last actor is farther from current position than all 16 retained. */
    setup(&v,1);memset(&s,0,sizeof s);v.tick=2;v.observed_world_level=4;
    s.physical_valid=1;s.physical_tick=1;s.physical_level=4;s.physical_x=fixed(4.2);s.physical_y=fixed(4.5);
    for(unsigned i=0;i<17;i++)acid(&v,4.20-.008*i,4.5);
    bot_acid_observe_exits(&s,&v);assert(s.acid_exit_count==16);
    unsigned closest=0,farthest=0;
    for(unsigned i=0;i<s.acid_exit_count;i++){closest|=s.acid_exits[i].x==v.acid[0].x;farthest|=s.acid_exits[i].x==v.acid[16].x;}
    printf("memory closest=%u farthest=%u retained=%u\n",closest,farthest,s.acid_exit_count);
    return passed!=total || !closest || farthest || !retreat;
}
