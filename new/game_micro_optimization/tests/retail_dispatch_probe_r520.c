/* Audit-only linker probe: never linked into distributed game executables.
 * Runs native AMP updates on a fixed-seed retail level, without rendering or
 * player/door ticks during measurement. The player is held at a legal, dense
 * floor cell. This is a deliberately controlled AI stress workload. */
#define _POSIX_C_SOURCE 200809L
#include "amp.h"
#include "collision.h"
#include "levels.h"
#include "player.h"
#include "maze.h"
#include "game_micro_optimization.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <inttypes.h>
static uint64_t hash=UINT64_C(14695981039346656037);
static void add(uint64_t v){for(unsigned i=0;i<8;i++){hash^=(uint8_t)(v>>(8*i));hash*=UINT64_C(1099511628211);}}
static uint64_t now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
static int enemy(const AvpAmp *a){return a->mode&&!a->host_static&&a->energy>0&&(a->flags&(1u<<AMP_KILLABLE))&&(a->creature<=AC_ACRAWL||a->creature==AC_AQUEEN);}
static void report(const char *tag){unsigned counts[40]={0},total=0,actors=0,modes=0;for(unsigned i=0;i<AVP_NUM_AMPS;i++){const AvpAmp*a=amp_data+i;if(a->mode||a->host_static)actors++;if(a->mode&&!a->host_static)modes++;if(enemy(a)){counts[a->creature]++;total++;}}printf("AI %s level=%d species=%d slots=%u modes=%u enemies=%u adult=%u predator=%u human=%u egg=%u facehug=%u crawl=%u queen=%u seed=%04x/%04x\n",tag,cur_level,player_type,actors,modes,total,counts[0],counts[1],counts[2],counts[3],counts[4],counts[5],counts[37],seed0,seed1);}
void __real_restore_level(void);void __real_UpdateAMPs(void);
/* Address layout changes with the dispatcher; normalize function pointers
 * by symbol name rather than relative code offset. Audit only. */
static struct { uintptr_t offset; uint64_t name; } modes[65536];
static unsigned nmodes;
static void load_modes(void){
    const char *path=getenv("AI_MODE_MAP");FILE *f=path?fopen(path,"r"):NULL;
    if(!f){fputs("Missing mode map\n",stderr);exit(2);}
    uint64_t off,id;
    while(fscanf(f,"%"SCNx64" %"SCNx64,&off,&id)==2){if(nmodes==65536)exit(2);modes[nmodes].offset=(uintptr_t)off;modes[nmodes++].name=id;}
    fclose(f);
}
static uint64_t mode_id(AvpAmpModeFn fn){
    uintptr_t off=(uintptr_t)fn-(uintptr_t)__real_UpdateAMPs;
    unsigned lo=0,hi=nmodes;
    while(lo<hi){unsigned mid=lo+(hi-lo)/2;if(modes[mid].offset<off)lo=mid+1;else hi=mid;}
    if(lo==nmodes||modes[lo].offset!=off){fprintf(stderr,"Unknown mode offset %"PRIxPTR"\n",off);exit(2);}return modes[lo].name;
}
static uint64_t empty_slots,static_slots,active_slots;

void __wrap_restore_level(void){static int once;if(!once++){seed0=0x1032u;seed1=0x4567u;}__real_restore_level();}
#ifdef COUNT_CALLS
static uint64_t calls[6], bands[5], widths[128];static int measuring;
typedef struct {s32 x,y;u16 w;u8 h;} SafeCall;
static SafeCall trace[262144];static unsigned trace_n;
int probe_base_los(const AvpXY*,const AvpXY*);u8 probe_base_safe(u8,s32,s32,u16);int probe_base_coll(s32,s32);void probe_base_vec(const AvpXY*,const AvpXY*,s32*,s32*);u16 probe_base_moves(u16,u16,u8,u16);
int __wrap_LineOfSight(const AvpXY*a,const AvpXY*b){if(measuring)calls[0]++;return probe_base_los(a,b);}
u8 __wrap_SafePos(u8 h,s32 x,s32 y,u16 w){if(measuring){calls[1]++;unsigned n=(u16)(w<<9),f=65535u-n;unsigned fx=(u16)x,fy=(u16)y;unsigned a=fx>=n&&fx<=f,b=fy>=n&&fy<=f;bands[n>f?3:a+b]++;if(w<128)widths[w]++;if(trace_n<sizeof trace/sizeof*trace)trace[trace_n++]=(SafeCall){x,y,w,h};}return probe_base_safe(h,x,y,w);}
int __wrap_AMPCollisions(s32 x,s32 y){if(measuring)calls[2]++;return probe_base_coll(x,y);}
void __wrap_Vector(const AvpXY*a,const AvpXY*b,s32*x,s32*y){if(measuring)calls[3]++;probe_base_vec(a,b,x,y);}
u16 __wrap_NMoves(u16 x,u16 y,u8 d,u16 n){if(measuring)calls[4]++;return probe_base_moves(x,y,d,n);}
#endif
/* Deterministic, legal target relocation at a fixed cadence, not a normal playthrough. */
static unsigned relocations, damage_ticks, attack_ticks, projectile_ticks;
static int select_combat_target(unsigned tick,const u8 *m,unsigned w,unsigned h){
    static const int d[16][2]={{0x6000,0},{-0x6000,0},{0,0x6000},{0,-0x6000},{0x6000,0x6000},{-0x6000,0x6000},{0x6000,-0x6000},{-0x6000,-0x6000},{0x5000,0},{-0x5000,0},{0,0x5000},{0,-0x5000},{0x7000,0},{-0x7000,0},{0,0x7000},{0,-0x7000}};
    unsigned start=(tick/20u*137u)%AVP_NUM_AMPS;
    for(unsigned j=0;j<AVP_NUM_AMPS;j++){
        const AvpAmp*a=&amp_data[(start+j)%AVP_NUM_AMPS];
        if(!enemy(a))continue;
        for(unsigned k=0;k<16;k++){
            s32 px=a->xpos+d[k][0],py=a->ypos+d[k][1];unsigned x=(u32)px>>16,y=(u32)py>>16;
            if(x>=w||y>=h||!m[(y*w+x)*8+5])continue;
            if(SafePos(68,px,py,46)!=AVP_COLL_SAFE||AMPCollisions(px,py))continue;
            AvpXY from={a->xpos,a->ypos},to={px,py};if(LineOfSight(&from,&to))continue;
            x_pos=(u32)px;y_pos=(u32)py;relocations++;return 1;
        }
    }
    return 0;
}
static void state_hash(void){add(seed0);add(seed1);add((u16)player_energy);add(x_pos);add(y_pos);for(unsigned i=0;i<AVP_NUM_AMPS;i++){const AvpAmp*a=amp_data+i;add(i);add(!!a->mode);add(a->host_static);if(!a->mode&&!a->host_static)continue;add((uint32_t)a->xpos);add((uint32_t)a->ypos);add(a->creature);add(a->animseq);add(a->animframe);add(a->angle);add((uint32_t)a->timer);add((uint16_t)a->xvel);add((uint16_t)a->yvel);add((uint16_t)a->ldir);add((uint32_t)a->xvector);add((uint32_t)a->yvector);add((uint16_t)a->energy);add((uint16_t)a->oldenergy);add(a->flags);add((uint16_t)a->yoffset);add((uint16_t)a->astype);/* Normalize native mode identity by symbol name across relinking. */if(a->mode)add(mode_id(a->mode)); }for(unsigned i=0;i<64*64;i++)add(collmap[i]);for(unsigned i=0;i<128*64;i++)add(objmap[i]);}
void __wrap_UpdateAMPs(void){
  unsigned ticks=300;const char*s=getenv("AI_TICKS");if(s)ticks=(unsigned)strtoul(s,NULL,10);if(!ticks||ticks>20000)exit(2);
  if(!avp_game_micro_opt_get()){fprintf(stderr,"AI probe requires enabled Game Micro-Optimization\n");exit(2);}
  load_modes();report("initial");unsigned w=avp_collision_maze_width(),h=avp_collision_maze_height();const u8*m=avp_collision_maze_data();unsigned best=0,bx=0,by=0;
  if(!m||w!=64||h!=64)exit(2);
  for(unsigned y=1;y<63;y++)for(unsigned x=1;x<63;x++){if(!m[(y*w+x)*8+5])continue;const s32 px=(s32)((x<<16)|32768u),py=(s32)((y<<16)|32768u);if(SafePos(68,px,py,46)!=AVP_COLL_SAFE||AMPCollisions(px,py))continue;unsigned n=0;for(unsigned i=0;i<AVP_NUM_AMPS;i++){const AvpAmp*a=amp_data+i;if(enemy(a)&&a->creature!=AC_EGG&&llabs((long long)a->xpos-px)<=9*65536&&llabs((long long)a->ypos-py)<=9*65536)n++;}if(n>best){best=n;bx=x;by=y;}}
  if(!best)exit(2);
  x_pos=(bx<<16)|32768u;y_pos=(by<<16)|32768u;printf("AI stress cell=%u,%u mobile_near=%u ticks=%u\n",bx,by,best,ticks);uint64_t total=0,max=0;state_hash();
  for(unsigned i=0;i<ticks;i++){if(i%20u==0)select_combat_target(i,m,w,h);/* Reset only health for a sustained target; no altered actor update logic. */player_energy=max_energy;avp_amp_set_beam_counter(i+(i>>4));
#ifdef COUNT_CALLS
  measuring=1;
#endif
  uint64_t t=now();__real_UpdateAMPs();t=now()-t;
#ifdef COUNT_CALLS
  measuring=0;
#endif
  total+=t;if(t>max)max=t;if(player_energy<max_energy)damage_ticks++;
  unsigned attacking=0,projectiles=0;for(unsigned j=0;j<AVP_NUM_AMPS;j++){const AvpAmp*a=&amp_data[j];if(!a->mode){empty_slots++;continue;}if(a->host_static){static_slots++;continue;}active_slots++;if(enemy(a)&&a->animseq>=AS_FIGHT1&&a->animseq<=AS_FIGHT6)attacking++;if(a->creature==AC_SMART||a->creature==AC_BOLT||a->creature==AC_DISK||a->creature==AC_FIRE)projectiles++;}attack_ticks+=attacking;projectile_ticks+=projectiles;state_hash();}
  report("final");printf("AI slots empty=%"PRIu64" static_live_mode=%"PRIu64" active=%"PRIu64"\n",empty_slots,static_slots,active_slots);printf("AI combat relocations=%u damage_ticks=%u attacking_actor_ticks=%u projectile_actor_ticks=%u\n",relocations,damage_ticks,attack_ticks,projectile_ticks);printf("AI time_ns=%"PRIu64" mean_us=%.3f max_us=%.3f hash=%016"PRIx64"\n",total,total/1000.0/ticks,max/1000.0,hash);
#ifdef COUNT_CALLS
  printf("AI calls LOS=%"PRIu64" SafePos=%"PRIu64" AMPCollisions=%"PRIu64" Vector=%"PRIu64" NMoves=%"PRIu64"\n",calls[0],calls[1],calls[2],calls[3],calls[4]);
  printf("AI SafePos bands corner=%"PRIu64" edge=%"PRIu64" middle=%"PRIu64" overlap=%"PRIu64"\n",bands[0],bands[1],bands[2],bands[3]);for(unsigned i=0;i<128;i++)if(widths[i])printf("AI SafePos width=%u count=%"PRIu64"\n",i,widths[i]);
  /* Replay recorded input coordinates against the final live maze; this
   * is a kernel comparison, not a simulation or door-state replay. */
  if(trace_n!=calls[1])exit(2);
  for(unsigned r=0;r<7;r++){unsigned sum=0;uint64_t t=now();for(unsigned k=0;k<256;k++)for(unsigned j=0;j<trace_n;j++){SafeCall q=trace[j];sum+=probe_base_safe(q.h,q.x,q.y,q.w);}t=now()-t;printf("AI replay round=%u calls=%u ns_per_call=%.3f checksum=%u\n",r,trace_n*256u,(double)t/(trace_n*256u),sum);}
#endif
  fflush(stdout);fflush(stderr);_Exit(0);
}
