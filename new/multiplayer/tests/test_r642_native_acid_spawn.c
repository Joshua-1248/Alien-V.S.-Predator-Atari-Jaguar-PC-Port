/* Dynamic observation: a new hazard appears after dry ticks, with static
 * peer collision squares. Actual MovePlayer; no AMP spawning or health. */
#define AVP_REUSE_NATIVE_PEER_FIXTURE
#include "test_r639_native_acid_peers.c"
#include "local_mp_move_guard.h"
static unsigned run(unsigned variant,unsigned count,int dm,int sp,int heading){
 memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);
 for(unsigned y=1;y<=7;y++)for(unsigned x=1;x<=7;x++)cells[8*(y*W+x)+5]=1;
 init(sp,heading*8192,0);avp_player_host_aim_options(0,0);avp_player_host_live_heading(0,0);
 x_pos=(u32)(4.5*65536);y_pos=(u32)(4.5*65536);
 AvpMpBotState s={0};AvpMpBotObservation v={0};
 v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};v.player_species=sp/4;v.deathmatch=dm;
 v.player_index=2;v.player_energy=v.max_energy=1000;v.observed_world_level=4;
 v.has_target=1;v.goal=AVP_MP_BOT_SUPPLY;v.target_x=x_pos;v.target_y=y_pos;
 peer_count=0;unsigned dry=0,hits=0;
 for(unsigned t=1;t<=100;t++){
  v.tick=t;v.x=x_pos;v.y=y_pos;v.heading=centre_angle;
  if(t==6){
   const double x=v.x/65536.0,y=v.y/65536.0;
   for(unsigned j=0;j<count;j++)add_acid(&v,x,y);
   static const double offsets[4][3][2]={{{.85,0}},{{.85,0},{-.85,0}},{{.85,0},{0,.85}},{{.85,0},{-.85,0},{0,.85}}};
   peer_count=variant==0?1:variant==3?3:2;
   for(unsigned j=0;j<peer_count;j++)peers[j]=(AvpMpBotProp){(u32)llround((x+offsets[variant][j][0])*65536),(u32)llround((y+offsets[variant][j][1])*65536),AVP_MP_PEER_CLEARANCE};
   v.prop_count=peer_count;memcpy(v.props,peers,peer_count*sizeof(peers[0]));
   v.target_x=(u32)(6.5*65536);v.target_y=(u32)(4.5*65536);
  }
  if(t>=6){unsigned n=contact_count(&v);hits+=n;if(!n){dry=t-6;break;}}
  v.nearby_peer_valid=0;double best=3.;
  for(unsigned j=0;j<peer_count;j++){
   assert(llabs((long long)v.x-peers[j].x)>=peers[j].halfwidth || llabs((long long)v.y-peers[j].y)>=peers[j].halfwidth);
   double d=hypot((v.x-(double)peers[j].x)/65536.,(v.y-(double)peers[j].y)/65536.);
   if(d<best){best=d;v.nearby_peer_valid=1;v.nearby_peer_index=j;v.nearby_peer_x=peers[j].x;v.nearby_peer_y=peers[j].y;}
  }
  memset(risk,0,sizeof risk);for(unsigned j=0;j<v.acid_count;j++)avp_mp_bot_acid_risk_mark(risk,v.acid[j].x,v.acid[j].y);
  avp_mp_bot_acid_route_memory(&s,&v,risk);
  AvpMpPlayerCommand c;avp_mp_bot_step_precise(&s,&v,0,&c);apply_cmd(&c,sp);
 }
 printf("variant=%u count=%u dm=%d species=%d heading=%d dry=%u hits=%u\n",variant,count,dm,sp/4,heading,dry,hits);
 return dry && dry<=35;
}
int main(void){unsigned pass=0,total=0;for(unsigned n=1;n<=2;n++)for(unsigned v=0;v<4;v++)for(int dm=0;dm<2;dm++)for(int sp=0;sp<=8;sp+=8)for(int h=0;h<8;h++){pass+=run(v,n,dm,sp,h);total++;}printf("%u/%u dynamic hazard cases escaped\n",pass,total);return pass!=total;}
