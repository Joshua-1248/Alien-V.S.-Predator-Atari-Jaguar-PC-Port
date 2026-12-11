/* Exercise emergency peer sweep without altering ordinary peer policy. */
#define main r638_fixture_main
#include "test_r638_acid_cluster.c"
#undef main
int main(void)
{
    AvpMpBotObservation v;
    setup(&v,1);acid(&v,4.5,4.5);acid(&v,4.5,4.5);
    v.player_collision_disabled=0;v.nearby_peer_valid=1;
    v.nearby_peer_x=fixed(5.35);v.nearby_peer_y=fixed(4.5);
    v.props[0]=(AvpMpBotProp){v.nearby_peer_x,v.nearby_peer_y,AVP_MP_PEER_CLEARANCE};
    v.prop_count=1;
    assert(!bot_peer_precision_clear(&v,-1,0,0.45));
    assert(bot_cluster_peer_clear(&v,-1,0,0.45));
    assert(bot_cluster_peer_clear(&v,1,0,0.12));
    assert(!bot_cluster_peer_clear(&v,1,0,0.45));
    assert(bot_cluster_peer_clear(&v,0,1,0.45));
    /* Second registered blocker is not necessarily the nearest peer. */
    v.props[1]=(AvpMpBotProp){fixed(4.5),fixed(5.2),AVP_MP_PEER_CLEARANCE};
    v.prop_count=2;
    assert(!bot_cluster_peer_clear(&v,0,1,0.45));
    assert(bot_cluster_peer_clear(&v,0,-1,0.45));
    /* Missing nearest-peer registration and saturated observations must
     * never grant speculative movement through unknown actors. */
    v.prop_saturated=1;assert(!bot_cluster_peer_clear(&v,-1,0,0.12));
    v.prop_saturated=0;v.props[0]=v.props[1];
    assert(!bot_cluster_peer_clear(&v,-1,0,0.12));
    v.player_collision_disabled=1;assert(bot_cluster_peer_clear(&v,-1,0,0.12));
    puts("PASS: short retreat, blocked long sweep, all registered peers, incomplete observation rejection, collision-disabled exemption, ordinary policy unchanged");
    return 0;
}
