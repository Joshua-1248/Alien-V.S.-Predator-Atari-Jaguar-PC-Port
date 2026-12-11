/* Full PC acid pool, duplicate actors, late slots and exact solid sweep. */
#define main r638_fixture_main
#include "test_r638_acid_cluster.c"
#undef main
int main(void){
    struct { uint32_t before; AvpMpBotObservation view; uint32_t after; } g;
    AvpMpBotObservation *v=&g.view;
    setup(v,1);g.before=0x12345678u;g.after=0x87654321u;
    assert(AVP_MP_BOT_MAX_ACID>=768u);
    for(unsigned i=0;i<300u;i++)assert(avp_mp_bot_acid_add(v,risk,fixed(1.5),fixed(1.5)));
    for(unsigned i=300;i<AVP_MP_BOT_MAX_ACID;i++)assert(avp_mp_bot_acid_add(v,risk,fixed(4.5),fixed(4.5)));
    assert(v->acid_count==AVP_MP_BOT_MAX_ACID);
    assert(bot_cluster_contacts(v,4.5,4.5)==AVP_MP_BOT_MAX_ACID-300u);
    assert(bot_cluster_contacts(v,1.5,1.5)==300u);
    assert(bot_cluster_overlaps(v,4.5,4.5,4.5,4.5));
    assert(risk[4u*64u+4u]==255u);
    assert(!avp_mp_bot_acid_add(v,risk,fixed(4.5),fixed(4.5)));
    assert(!avp_mp_bot_acid_add(v,risk,UINT32_MAX,fixed(4.5)));
    assert(g.before==0x12345678u && g.after==0x87654321u);
    assert(v->acid_count==AVP_MP_BOT_MAX_ACID);
    printf("full pool: %u precise hazards, %u late-slot contacts, guards intact\n",v->acid_count,bot_cluster_contacts(v,4.5,4.5));
    unsigned tested=0;
    for(unsigned disabled=0;disabled<2;disabled++)for(unsigned n=0;n<16;n++){
        setup(v,1);v->player_collision_disabled=disabled;
        const double ang=n*2.0*BOT_PI/16.0,dx=cos(ang),dy=sin(ang);
        v->props[0]=(AvpMpBotProp){fixed(4.5+dx*.32),fixed(4.5+dy*.32),fixed(.07)};
        v->prop_count=1;
        assert(!bot_cluster_peer_clear(v,dx,dy,.45));
        assert(bot_cluster_peer_clear(v,-dx,-dy,.45));
        v->prop_saturated=1;assert(!bot_cluster_peer_clear(v,-dx,-dy,.45));
        tested++;
    }
    printf("%u solid-only sweep configurations passed (collision enabled/disabled)\n",tested);
    return 0;
}
