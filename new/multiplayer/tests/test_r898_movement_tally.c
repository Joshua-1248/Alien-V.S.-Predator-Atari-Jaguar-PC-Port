/* R898: exercise the real multiplayer settings and match accounting. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "local_mp_deathmatch.h"
#include "pc/pc_double_movement.h"
int main(void){
 AvpLocalMpSetup s; AvpMpDeathmatch m;
 avp_local_mp_defaults(&s);s.game_mode=AVP_MP_DEATHMATCH;
 assert(s.dm_fast_movement==0);
 for(unsigned i=1;i<=4;i++){assert(avp_local_mp_adjust(&s,AVP_LOCAL_MP_FAST_ROW,1));assert(s.dm_fast_movement==i%4);}
 for(unsigned i=1;i<=4;i++){assert(avp_local_mp_adjust(&s,AVP_LOCAL_MP_FAST_ROW,-1));assert(s.dm_fast_movement==(4-i)%4);}
 for(unsigned i=0;i<4;i++){
  uint32_t max=12000;int16_t shift=4;
  avp_mp_dm_speed(i!=0,&max,&shift);
  assert(avp_pc_move_max(max,i,i!=0)==12000*(i+1));
  assert(avp_pc_move_accel(16000,shift,i,i!=0)==1000*(int)(i+1));
 }
 s.dm_fast_movement=3;avp_local_mp_validate(&s);assert(s.dm_fast_movement==3);
 s.dm_fast_movement=4;avp_local_mp_validate(&s);assert(s.dm_fast_movement==0);
 s.players=2;s.bot_count=2;s.dm_score_limit=2;s.dm_time_limit=1;
 avp_mp_dm_init(&m,&s);assert(m.players==4);
 avp_mp_dm_kill(&m,0,1);avp_mp_dm_kill(&m,1,1);avp_mp_dm_kill(&m,99,2);
 assert(m.kills[0]==1&&m.frags[0][1]==1&&m.frags[1][1]==1&&m.deaths[1]==2&&m.uncredited[2]==1);
 avp_mp_dm_kill(&m,0,3);assert(m.finished&&m.winner==0&&m.kills[0]==2&&m.frags[0][3]==1);
 avp_mp_dm_tick(&m);avp_mp_dm_kill(&m,1,0);assert(!m.elapsed_ticks&&!m.kills[1]&&!m.deaths[0]);
 s.dm_score_limit=0;avp_mp_dm_init(&m,&s);avp_mp_dm_kill(&m,3,1);
 for(unsigned i=0;i<599;i++){avp_mp_dm_tick(&m);}assert(!m.finished);avp_mp_dm_tick(&m);assert(m.finished&&m.winner==3);
 avp_mp_dm_init(&m,&s);avp_mp_dm_kill(&m,0,1);avp_mp_dm_kill(&m,1,0);
 for(unsigned i=0;i<600;i++){avp_mp_dm_tick(&m);}assert(m.finished&&m.winner==AVP_LOCAL_MP_MAX_ACTORS);
 s.players=4;s.bot_count=AVP_LOCAL_MP_MAX_BOTS;avp_mp_dm_init(&m,&s);assert(m.players==AVP_LOCAL_MP_MAX_ACTORS);
 avp_mp_dm_kill(&m,m.players-1,0);assert(m.frags[m.players-1][0]==1);
 puts("PASS movement selector 1x-4x, acceleration, score/time winners, ties, suicides, uncredited deaths and 68-actor tally");return 0;
}
