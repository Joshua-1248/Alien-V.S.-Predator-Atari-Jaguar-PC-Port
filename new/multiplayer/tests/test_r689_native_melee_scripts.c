/* Native movement + actual weapon script FIRE frames + native damage. */
#define AVP_R689_NATIVE_SCRIPTS 1
#define hugkill fixture_unused_hugkill
#include "test_r672_native_patrol.c"
#undef main
#undef hugkill
#include "local_mp_weapon_native.h"
#include "collectables.h"
#include "music.h"
extern s16 hugkill;
extern void avp_weapons_mp_predator_deathmatch(int);
uintptr_t savegame;
AvpAmmoInfo ammo_info[6];
s16 medpak,alien_bite;
volatile u32 joy_edge=UINT32_MAX;
u32 TFX(unsigned id){(void)id;return 0;}
void StopLoop(u32 id){(void)id;}
void KillSfx(u32 id){(void)id;}
u32 avp_music_placed_voice(unsigned d,unsigned v){(void)d;(void)v;return 0;}
AvpAmp *player_weapon(s32 a,s32 b,u16 c,u16 d,s32 e,s32 f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return NULL;}
int avp_doors_predator_melee_jammed(s16 weapon,u32 distance){(void)weapon;(void)distance;return 0;}
static double fast_step=0.13;
static unsigned diagonal_min_hits,diagonal_min_damage;
static unsigned wrist_fired,wrist_hits,wrist_damage;
static unsigned fired,hit,by_weapon[5],hit_by_weapon[5];
static unsigned fast_alien_fired,fast_alien_hits,fast_alien_damage;
static unsigned fast_combi_fired,fast_combi_hits,fast_combi_damage;
static AvpAmp *native_shot(s16 damage,u32 distance,u16 width){
    assert(damage>0 && distance==0x9000u && width==20 && cur_wepno>=1 && cur_wepno<=4);
    fired++;by_weapon[cur_wepno]++;
    AvpAmp *a=TestSpark();hit+=a==&rim_amps[7];hit_by_weapon[cur_wepno]+=a==&rim_amps[7];return a;
}
static void script_melee(unsigned sp,unsigned heading,unsigned collision,unsigned variant,unsigned tactic,unsigned weapon){
    memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);peer_count=0;
    for(unsigned y=10;y<54;y++)for(unsigned x=10;x<54;x++)cells[8*(y*W+x)+5]=1;
    AvpMpBotState s={0};AvpMpBotObservation v={0};AvpMpPlayerCommand c;
    v.map=(AvpMpBotMap){cells,W,W,flags,NULL,0,risk,NULL,0};
    init(sp,heading,0);x_pos=26*65536+32768;y_pos=26*65536+32768;
    player_energy=max_energy=2000;score=0;hugkill=hug_recov=0;cheat=0;
    InitSwing();InitWeps();InitPredAvail();cur_weps=sp==4?0x0e:0x1e;avp_weapons_mp_predator_deathmatch(sp==8);cur_wepno=sp==4?2:weapon;new_wepno=0;wep_fire=0;new_weapon();
    for(unsigned t=0;t<30;t++)UpdtScrOverlays();
    v.player_species=sp/4;v.alien_weapon_valid=sp==4;v.predator_owned=0x1e;v.player_energy=v.max_energy=2000;
    v.goal=tactic?AVP_MP_BOT_COCOON:AVP_MP_BOT_HOSTILE;v.has_target=v.hostile_target=v.target_visible=v.target_energy_positive=1;
    v.observed_world_level=2;v.target_slot=tactic?7:AVP_NUM_AMPS+67u;v.deathmatch=!tactic;v.target_is_marine=1;v.player_collision_disabled=!collision;
    const double initial_angle=heading*6.283185307179586/65536.;
    const double scale=0xb7f0/fmax(fabs(cos(initial_angle)),fabs(sin(initial_angle)));
    const int32_t dx=(int32_t)lround(scale*cos(initial_angle)),dy=(int32_t)lround(-scale*sin(initial_angle));
    v.target_x=x_pos+dx;v.target_y=y_pos+dy;
    if(collision){peer_count=1;peers[0]=(AvpMpBotProp){v.target_x,v.target_y,AVP_MP_PEER_CLEARANCE};v.props[0]=peers[0];v.prop_count=1;v.nearby_peer_valid=1;v.nearby_peer_x=v.target_x;v.nearby_peer_y=v.target_y;}
    memset(rim_amps,0,sizeof rim_amps);AvpAmp *target=&rim_amps[7];target->host_static=1;target->flags=1u<<AMP_KILLABLE;target->xpos=v.target_x;target->ypos=v.target_y;target->energy=30000;
    seed0=0x1245u;seed1=0x4567u;fired=hit=0;memset(by_weapon,0,sizeof by_weapon);memset(hit_by_weapon,0,sizeof hit_by_weapon);avp_mazescrn_set_shot_callback(native_shot);
    unsigned overlaps=0;const double a=heading*6.283185307179586/65536.;double tx=v.target_x/65536.,ty=v.target_y/65536.;
    for(unsigned tick=1;tick<=120;tick++){
        const double step=variant==0?0.018:variant==1?0.065:fast_step,sign=(tick%48u)<24u?1.0:-1.0;
        const double nx=tx+sin(a)*step*sign,ny=ty+cos(a)*step*sign;
        if(!collision || fabs(nx-x_pos/65536.)>=AVP_MP_PEER_CLEARANCE/65536. || fabs(ty-y_pos/65536.)>=AVP_MP_PEER_CLEARANCE/65536.)tx=nx;
        if(!collision || fabs(tx-x_pos/65536.)>=AVP_MP_PEER_CLEARANCE/65536. || fabs(ny-y_pos/65536.)>=AVP_MP_PEER_CLEARANCE/65536.)ty=ny;
        v.target_x=(u32)(tx*65536.);v.target_y=(u32)(ty*65536.);target->xpos=v.target_x;target->ypos=v.target_y;
        if(collision){peers[0].x=v.target_x;peers[0].y=v.target_y;v.props[0]=peers[0];v.nearby_peer_x=v.target_x;v.nearby_peer_y=v.target_y;}
        AvpMpWeaponEngineState w;assert(avp_mp_weapon_native_capture(&w));v.current_weapon=w.cur_wepno;v.alien_weapon_busy=w.wep_animptr!=NULL;v.alien_weapon_equipping=w.wep_desel||w.mp_equip_phase;
        for(unsigned i=0;i<3;i++)v.alien_charge[i]=w.ammo_info[i].cur;
        v.target_is_stunned=!!(target->flags&(1u<<AMP_STUN));v.x=x_pos;v.y=y_pos;v.heading=centre_angle;v.tick=tick;
        avp_mp_bot_step_precise(&s,&v,max_avel,&c);apply_cmd(&c,sp);
        unsigned b=c.digital_actions;
        if(sp==4){unsigned selected=(b&(1u<<AVP_MP_ALIEN_TAIL))?1u:(b&(1u<<AVP_MP_ALIEN_BITE))?3u:(b&(1u<<AVP_MP_ALIEN_CLAW))?2u:0u;new_wepno=(s16)(selected?selected:2u);wep_fire=selected?0xff:0;}
        else wep_fire=(b&(1u<<AVP_MP_FIRE))?0xff:0;
        UpdtScrOverlays();
        if(collision && llabs((long long)x_pos-v.target_x)<AVP_MP_PEER_CLEARANCE && llabs((long long)y_pos-v.target_y)<AVP_MP_PEER_CLEARANCE)overlaps++;
    }
    avp_mazescrn_set_shot_callback(NULL);
    printf("R689 script species=%u heading=%u collision=%u variant=%u tactic=%u weapon=%u fire=%u hit=%u slot1=%u slot2=%u slot3=%u slot4=%u damage=%d overlap=%u\n",sp,heading,collision,variant,tactic,weapon,fired,hit,by_weapon[1],by_weapon[2],by_weapon[3],by_weapon[4],30000-target->energy,overlaps);fflush(stdout);
    assert(fired>0 && hit>0 && target->energy<30000 && !overlaps);
    if(variant<2){
        assert(fired==hit);
        if((heading&8192u) && collision && sp==8 && weapon==1 && variant==1)
            assert(hit>=8 && target->energy<=30000-590);
    }
    if((heading&8192u) && collision && sp==8 && variant==2){
        assert(fired>=4 && hit==fired);
        assert(target->energy<=30000-(weapon==1?374:114));
    }
    if(sp==4 && tactic){assert(hit_by_weapon[1]>=1 && hit_by_weapon[2]>=2 && !by_weapon[3]);}
    if(sp==4 && !tactic){assert(hit_by_weapon[3]>=1 && by_weapon[2]>=1 && (variant==2 || hit_by_weapon[2]>=1));}
    if(sp==8)assert(hit_by_weapon[weapon]==hit);
    if(variant==3){
        assert(hit>=diagonal_min_hits && target->energy<=30000-(int)diagonal_min_damage);
        if(fast_step<=0.10)assert(fired==hit);
    }
    if(sp==8 && weapon==1 && !collision && variant==2){wrist_fired+=fired;wrist_hits+=hit;wrist_damage+=30000-target->energy;}
    if(sp==8 && weapon==4 && !collision && variant==2){fast_combi_fired+=fired;fast_combi_hits+=hit;fast_combi_damage+=30000-target->energy;}
    if(sp==4 && !tactic && variant==2){fast_alien_fired+=fired;fast_alien_hits+=hit;fast_alien_damage+=30000-target->energy;}
}
/* Compare pending-FIRE observations against actual original weapon ticks. */
static void windup_timing(void)
{
    unsigned cases=0;
    for(unsigned sp=4;sp<=8;sp+=4)for(unsigned weapon=1;weapon<= (sp==4?3u:4u);weapon++){
        if(sp==8 && weapon!=1 && weapon!=4)continue;
        init(sp,0,0);player_energy=max_energy=2000;hugkill=hug_recov=0;cheat=0;
        InitSwing();InitWeps();InitPredAvail();cur_weps=sp==4?0x0e:0x1e;
        avp_weapons_mp_predator_deathmatch(sp==8);cur_wepno=weapon;new_wepno=0;wep_fire=0;new_weapon();
        AvpMpWeaponEngineState w;
        for(unsigned t=0;t<30;t++){assert(avp_mp_weapon_native_capture(&w));assert(!avp_mp_melee_pending_fire(&w,sp));UpdtScrOverlays();}
        fired=0;avp_mazescrn_set_shot_callback(native_shot);wep_fire=0xff;
        unsigned expected=0,seen=0;
        for(unsigned t=1;t<=25;t++){
            assert(avp_mp_weapon_native_capture(&w));unsigned pending=avp_mp_melee_pending_fire(&w,sp);
            if(pending){assert(!fired);if(expected)assert(expected==t+pending-1);else expected=t+pending-1;seen++;}
            unsigned old=fired;UpdtScrOverlays();wep_fire=0;
            if(fired!=old)assert(expected==t);
        }
        assert(fired==1 && seen && expected);cases++;
        avp_mazescrn_set_shot_callback(NULL);
        printf("R699 native windup species=%u weapon=%u observed=%u FIRE tick=%u\n",sp,weapon,seen,expected);
    }
    assert(cases==5);
}
int main(void){windup_timing();if(getenv("AVP_WINDUP_ONLY"))return 0;for(unsigned sp=4;sp<=8;sp+=4)for(unsigned h=0;h<65536;h+=16384)for(unsigned c=0;c<2;c++)for(unsigned v=0;v<3;v++)for(unsigned w=sp==4?2:1;w<=4;w+=3)script_melee(sp,h,c,v,0,w);for(unsigned h=0;h<65536;h+=16384)for(unsigned v=0;v<3;v++)script_melee(4,h,1,v,1,2);
    printf("R689 fast Alien aggregate fire=%u hit=%u damage=%u\n",fast_alien_fired,fast_alien_hits,fast_alien_damage);
    assert(fast_alien_hits>=114 && fast_alien_damage>=9428);
    printf("R690 fast free-peer Combi-Stick aggregate fire=%u hit=%u damage=%u\n",fast_combi_fired,fast_combi_hits,fast_combi_damage);
    assert(fast_combi_fired>=44 && fast_combi_hits>=34 && fast_combi_damage>=706);
    printf("R691 fast free-peer Wrist Blades fire=%u hit=%u damage=%u\n",wrist_fired,wrist_hits,wrist_damage);
    assert(wrist_fired<=24 && wrist_hits>=20 && wrist_damage>=1768);
    /* Nearby speeds, including two outside the revised spacing band. */
    const double speeds[]={0.11,0.12,0.14,0.15,0.16};
    const unsigned min_hits[]={24,24,20,20,16};
    const unsigned min_damage[]={1936,1948,1784,1780,1544};
    const unsigned max_fire[]={28,28,24,24,16};
    for(unsigned i=0;i<sizeof speeds/sizeof speeds[0];i++){
        fast_step=speeds[i];wrist_fired=wrist_hits=wrist_damage=0;
        for(unsigned h=0;h<65536;h+=16384)script_melee(8,h,0,2,0,1);
        printf("R691 Wrist Blades speed=%.2f fire=%u hit=%u damage=%u\n",fast_step,wrist_fired,wrist_hits,wrist_damage);
        assert(wrist_fired<=max_fire[i] && wrist_hits>=min_hits[i] && wrist_damage>=min_damage[i]);
    }
    fast_step=0.13;
    for(unsigned h=8192;h<65536;h+=16384)for(unsigned c=0;c<2;c++)
        for(unsigned v=0;v<3;v++){script_melee(4,h,c,v,0,2);script_melee(8,h,c,v,0,1);script_melee(8,h,c,v,0,4);}
    const double diagonal_speeds[]={0.04,0.05,0.08,0.09,0.10,0.11,0.12,0.14,0.15,0.16};
    const unsigned diagonal_hits[]={8,8,8,7,7,7,5,2,2,2};
    const unsigned diagonal_damage[]={584,584,604,555,559,566,443,194,196,189};
    for(unsigned i=0;i<sizeof diagonal_speeds/sizeof diagonal_speeds[0];i++){
        fast_step=diagonal_speeds[i];
        diagonal_min_hits=diagonal_hits[i];diagonal_min_damage=diagonal_damage[i];
        printf("R693 diagonal solid speed=%.2f\n",fast_step);
        for(unsigned h=8192;h<65536;h+=16384){
            script_melee(8,h,1,3,0,1);
            if(i==5 || i==6)assert(fired==hit);
            if(i==7)assert(fired<=3 && hit>=2);
            if(i==9)assert(fired==hit && hit>=2);
        }
    }
    /* Off-axis headings and intermediate high speeds stress the axial controller. */
    const double sweep_speeds[]={0.125,0.135,0.14,0.145,0.15,0.155,0.16,0.17};
    for(unsigned i=0;i<sizeof sweep_speeds/sizeof sweep_speeds[0];i++){
        fast_step=sweep_speeds[i];diagonal_min_hits=1;diagonal_min_damage=1;
        printf("R694 solid sweep speed=%.3f\n",fast_step);
        for(unsigned h=4096;h<65536;h+=8192){
            script_melee(8,h,1,3,0,1);
            if(i==4 || i==6)assert(fired==hit && hit>=4);
        }
    }
    /* R695: intermediate symmetric headings, including the edges of the speed band. */
    const double symmetric_speeds[]={0.105,0.115,0.125,0.135,0.145,0.155,0.165};
    for(unsigned i=0;i<sizeof symmetric_speeds/sizeof symmetric_speeds[0];i++){
        fast_step=symmetric_speeds[i];diagonal_min_hits=1;diagonal_min_damage=1;
        printf("R695 symmetric sweep speed=%.3f\n",fast_step);
        for(unsigned h=8192;h<65536;h+=16384){
            script_melee(8,h,1,3,0,1);
            if(i==1)assert(hit>=6);
            if(i==5 || i==6)assert(fired==hit && hit>=2);
        }
    }
    /* R696: intermediate symmetric and near-symmetric target velocities. */
    const double holdout_speeds[]={0.102,0.108,0.112,0.118,0.122,0.128};
    for(unsigned i=0;i<sizeof holdout_speeds/sizeof holdout_speeds[0];i++){
        fast_step=holdout_speeds[i];diagonal_min_hits=1;diagonal_min_damage=1;
        printf("R696 mid-speed holdout speed=%.3f\n",fast_step);
        for(unsigned h=8192;h<65536;h+=16384)
            for(int offset=-512;offset<=512;offset+=512){
                static const unsigned symmetric_hits[]={1,7,7,5,5,1};
                static const unsigned symmetric_damage[]={1,566,568,445,443,1};
                diagonal_min_hits=offset?1:symmetric_hits[i];
                diagonal_min_damage=offset?1:symmetric_damage[i];
                script_melee(8,(unsigned)((int)h+offset),1,3,0,1);
                if(!offset && i>=1 && i<=4)assert(fired==hit);
            }
    }
    return 0;}
