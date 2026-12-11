#ifdef NDEBUG
#undef NDEBUG
#endif
#include "amp.h"
#include "player.h"
#include "collision.h"
#include "hud.h"
#include "avp_runtime.h"
#include "../amp_projectile_r524.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
s16 cur_level=1,num_cocoons,game_over,key_lock;
u8 acs_level;
u32 ccn_xsave,ccn_ysave,x_pos,y_pos,fire_distance;
AvpCocoonState cocoon_data[AVP_MAX_COCOONS];
s32 score;
u16 invisflag;
s16 player_energy,player_type,use_cocoon;
void place_grid(void){}
void MakeCocoon(u32 x,u32 y){(void)x;(void)y;}
int LineOfSight(const AvpXY *a,const AvpXY *b){(void)a;(void)b;return 0;}
s32 sin_d0(u16 a){(void)a;return 0;}
s32 cos_d0(u16 a){(void)a;return 0x4000;}
u16 avp_random(void){return 1;}
static void dummy(AvpAmp *a){(void)a;}
static int ref(int32_t a,int32_t b,unsigned lim){return llabs((long long)a-b)<=lim;}
int main(void){
    unsigned axis=0, cases=0;
    const unsigned limits[]={25u<<9,31u<<9,41u<<9};
    const int32_t bases[]={INT32_MIN,-65536,0,63*65536,INT32_MAX-65535};
    for(unsigned i=0;i<3;i++)for(unsigned j=0;j<5;j++)for(int d=-65535;d<=65535;d++){
        int32_t a=bases[j]+(d>0?d:0),b=bases[j]+(d<0?-d:0);
        assert(ref(a,b,limits[i])==avp_amp_projectile_axis_r524(a,b,limits[i]));axis++;
    }
    InitAMPs();build_level();
    AvpAmp *v=amp_req(); AvpAmp shot; memset(&shot,0,sizeof shot);
    const unsigned types[]={AC_BOLT,AC_SMART,AC_FIRE,AC_DISK};
    for(unsigned i=0;i<4;i++)for(unsigned j=0;j<3;j++)for(unsigned k=0;k<8;k++)for(int dx=-2;dx<=2;dx++)for(int dy=-2;dy<=2;dy++)for(unsigned sign=0;sign<4;sign++){
        unsigned lim=limits[i<2?i:2];
        unsigned x=j==0?0:j==1?3:63,y=x;
        shot.xpos=(s32)((x<<16)|32768u);shot.ypos=(s32)((y<<16)|32768u);
        shot.creature=types[i];shot.xvel=0;shot.flags=1u<<AMP_PHIT;
        v->xpos=shot.xpos+((sign&1)?-1:1)*((int)lim+dx);v->ypos=shot.ypos+((sign&2)?-1:1)*((int)lim+dy);
        v->mode=dummy;v->host_static=0;v->energy=2000;v->flags=1u<<AMP_CLOSEHIT;v->creature=AC_ALIEN;
        unsigned marker=1;
        switch(k){case 1:marker=0;break;case 2:marker=0xffff;break;case 3:shot.xvel=1;break;case 4:v->mode=NULL;break;case 5:v->mode=NULL;v->host_static=1;break;case 6:v->xpos^=0x10000;break;case 7:v->ypos^=0x10000;break;}
        collmap[y*AVP_AMP_GRID_W+x]=(u16)marker;
        int hit=(k==0||k==5)&&ref(shot.xpos,v->xpos,lim)&&ref(shot.ypos,v->ypos,lim);
        assert(weapon_hit(&shot)==(hit?v:NULL));
        int damage=i==0?100:i==1?50:i==2?10:0;
        assert(v->energy==2000-(hit?damage:0));
        assert(v->flags==(hit?(1u<<AMP_PHIT):(1u<<AMP_CLOSEHIT)));cases++;
    }
    printf("R524 projectile parity: %u axis comparisons, %u real weapon_hit cases\n",axis,cases);return 0;
}
