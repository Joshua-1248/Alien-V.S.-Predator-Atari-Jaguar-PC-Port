#ifdef NDEBUG
#undef NDEBUG
#endif
#include "amp.h"
#include "player.h"
#include "collision.h"
#include "hud.h"
#include "avp_runtime.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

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

extern void avp_test_bind_grid_fixture(int);
extern void avp_test_floorless_cell(unsigned,unsigned);
static void dummy(AvpAmp *a){(void)a;}
static int check(unsigned kind,int dx,int dy,int diagonal)
{
    const s32 ox=(3<<16)|(dx>0?0xf000:0x1000);
    const s32 oy=(3<<16)|(dy>0?0xf000:0x1000);
    const unsigned cx=(unsigned)(3+(diagonal?dx:0)),cy=(unsigned)(3+dy);
    InitAMPs();build_level();avp_test_bind_grid_fixture(1);
    AvpAmp *a=amp_req(),*b=amp_req();
    a->creature=AC_ALIEN;a->mode=chase_player;a->animseq=AS_RUN;
    a->energy=a->oldenergy=100;a->xpos=ox;a->ypos=oy;
    a->xvel=a->yvel=0x1800;
    x_pos=(u32)(ox+dx*0x20000);y_pos=(u32)(oy+dy*0x20000);
    b->xpos=(s32)((cx<<16)|0x8000);b->ypos=(s32)((cy<<16)|0x8000);
    unsigned block=0;u16 marker=2;
    switch(kind){
        case 0: marker=0;break;
        case 1: marker=0xffff;break; /* authored floor, placement-only */
        case 2: marker=0xffff;avp_test_floorless_cell(cx,cy);block=1;break;
        case 3: b->mode=NULL;b->host_static=0;break;
        case 4: b->mode=dummy;b->xpos=0x18000;break;
        case 5: b->mode=dummy;block=1;break;
        case 6: b->mode=NULL;b->host_static=1;block=1;break;
        case 7: marker=0xfffe;block=1;break;
        case 8: marker=0xffff;avp_test_bind_grid_fixture(0);block=1;break;
    }
    collmap[cy*AVP_AMP_GRID_W+cx]=marker;
    chase_player(a);
    if(a->xpos!=ox+dx*0x1800 || a->ypos!=oy+(block?0:dy*0x1800)){
        fprintf(stderr,"FAIL case %u dx=%d dy=%d diagonal=%d pos=%x,%x expected=%x,%x\n",kind,dx,dy,diagonal,(unsigned)a->xpos,(unsigned)a->ypos,(unsigned)(ox+dx*0x1800),(unsigned)(oy+(block?0:dy*0x1800)));return 0;
    }
    return 1;
}
int main(void){
    player_type=PT_HUMAN;invisflag=0;discflag=0;
    avp_amp_set_attacks_disabled(1);avp_amp_set_normalize_diagonal_enemy_movement_speed(0);
    unsigned cases=0,failed=0;
    for(unsigned kind=0;kind<9;kind++)for(int dx=-1;dx<=1;dx+=2)for(int dy=-1;dy<=1;dy+=2)for(int diagonal=0;diagonal<2;diagonal++){
        if(!check(kind,dx,dy,diagonal))failed++;
        cases++;
    }
    printf("R523 real chase: %u/%u cases passed\n",cases-failed,cases);
    return failed!=0;
}
