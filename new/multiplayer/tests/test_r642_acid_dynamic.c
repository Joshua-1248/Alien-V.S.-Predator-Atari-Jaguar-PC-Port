/* Exact movement policy checks for a newly observed single acid actor.
 * The live game still owns damage, collision, timing and spawning. */
#define main r638_fixture_main
#include "test_r638_acid_cluster.c"
#undef main
int main(void){
    AvpMpBotObservation v;AvpMpBotState s;AvpMpPlayerCommand c;
    unsigned passed=0;
    const unsigned moves=(1u<<AVP_MP_FORWARD)|(1u<<AVP_MP_BACKWARD)|
                         (1u<<AVP_MP_STRAFE_LEFT)|(1u<<AVP_MP_STRAFE_RIGHT);
    for(unsigned rotation=0;rotation<4;rotation++)for(unsigned sp=0;sp<3;sp+=2){
        setup(&v,1);memset(&s,0,sizeof s);memset(&c,0,sizeof c);
        v.player_species=sp;v.player_collision_disabled=0;
        v.heading=rotation*0x40000000u;
        double h=v.heading*(2*BOT_PI/4294967296.0),fx=cos(h),fy=-sin(h);
        v.prop_count=2;v.nearby_peer_valid=1;
        v.props[0]=(AvpMpBotProp){fixed(4.5+.85*fx),fixed(4.5+.85*fy),AVP_MP_PEER_CLEARANCE};
        v.props[1]=(AvpMpBotProp){fixed(4.5-.85*fx),fixed(4.5-.85*fy),AVP_MP_PEER_CLEARANCE};
        v.nearby_peer_x=v.props[0].x;v.nearby_peer_y=v.props[0].y;
        c.actions=c.digital_actions=(1u<<AVP_MP_FORWARD)|(1u<<AVP_MP_FIRE);
        AvpMpPlayerCommand unchanged=c;
        bot_cluster_idle_escape(&s,&v,&c);assert(!memcmp(&unchanged,&c,sizeof c));
        acid(&v,4.5,4.5);bot_cluster_idle_escape(&s,&v,&c);
        assert((c.analog_axis_mask&3)==3 && hypot(c.analog_forward,c.analog_strafe)>.6);
        assert((c.actions&(1u<<AVP_MP_FIRE)) && (c.digital_actions&(1u<<AVP_MP_FIRE)));
        assert(!(c.digital_actions&moves));
        double dx=c.analog_forward*fx-c.analog_strafe*fy,dy=c.analog_forward*fy+c.analog_strafe*fx,len=hypot(dx,dy);
        assert(bot_cluster_peer_clear(&v,dx/len,dy/len,.12));
        assert(!bot_cluster_contacts(&v,4.5+.45*dx/len,4.5+.45*dy/len));
        /* R644: a larger crowd must not trigger a moving override until
         * three consecutive stationary native observations are recorded. */
        v.prop_count=4;
        v.props[2]=(AvpMpBotProp){fixed(2.0),fixed(2.0),AVP_MP_PEER_CLEARANCE};
        v.props[3]=(AvpMpBotProp){fixed(7.0),fixed(7.0),AVP_MP_PEER_CLEARANCE};
        c=unchanged;s.physical_stall=2;bot_cluster_idle_escape(&s,&v,&c);
        assert(!memcmp(&unchanged,&c,sizeof c));
        c=unchanged;s.physical_stall=3;bot_cluster_idle_escape(&s,&v,&c);
        assert((c.analog_axis_mask&3)==3 && hypot(c.analog_forward,c.analog_strafe)>.6);
        assert(c.digital_actions&(1u<<AVP_MP_FIRE));
        c=unchanged;v.prop_saturated=1;bot_cluster_idle_escape(&s,&v,&c);
        assert(!memcmp(&unchanged,&c,sizeof c));v.prop_saturated=0;
        v.prop_count=2;s.physical_stall=0;
        /* Existing exclusions, and fail-closed geometry. */
        c=unchanged;v.facehugged=1;bot_cluster_idle_escape(&s,&v,&c);assert(!memcmp(&unchanged,&c,sizeof c));v.facehugged=0;
        c=unchanged;v.player_species=AVP_MP_ALIEN;bot_cluster_idle_escape(&s,&v,&c);assert(!memcmp(&unchanged,&c,sizeof c));v.player_species=sp;
        c=unchanged;v.prop_saturated=1;bot_cluster_idle_escape(&s,&v,&c);assert(!memcmp(&unchanged,&c,sizeof c));v.prop_saturated=0;
        /* A despawned puddle is not an eternal remembered roadblock. */
        v.tick=2;v.observed_world_level=4;s.physical_valid=1;s.physical_level=4;s.physical_tick=1;
        s.physical_x=fixed(4.5);s.physical_y=fixed(4.5);v.x=fixed(4.9);
        bot_acid_observe_exits(&s,&v);assert(s.acid_exit_count==1);
        v.tick=3;s.physical_tick=2;s.physical_x=v.x;s.physical_y=v.y;v.acid_count=0;
        bot_acid_observe_exits(&s,&v);assert(!s.acid_exit_count && !s.acid_contact_count);
        passed++;
    }
    printf("%u/8 dynamic command, immunity, saturation, despawn cases passed\n",passed);return 0;
}
