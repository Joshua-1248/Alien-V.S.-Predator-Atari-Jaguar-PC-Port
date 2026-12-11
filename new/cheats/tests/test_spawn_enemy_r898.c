/* Exercise the actual shared AMP allocator, template and collision APIs. */
#include "amp.h"
#include "collision.h"
#include "doors.h"
#include "levels.h"
#include "maze.h"
#include "player.h"
#include "../../prototype_levels/prototype_access_r878.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
extern s16 cur_level;
static u8 cells[8*8*8];
static void reset(int group){
    avp_april_access_mode_r878(group);cur_level=1;player_type=PT_HUMAN;
    InitAMPs();avp_amp_bind_retail_source_templates_and_random();build_level();
    memset(cells,0,sizeof cells);for(unsigned i=0;i<64;i++)cells[i*8+5]=1;
    avp_collision_bind_maze(cells,8,8);memset(collmap,0,sizeof collmap);memset(objmap,0,sizeof objmap);
}
int main(void){
    const unsigned creatures[]={AC_ALIEN,AC_ACRAWL,AC_HUMAN,AC_PREDATOR,AC_FACEHUG,AC_EGG,AC_AQUEEN};
    const unsigned retail[]={30,30,50,300,20,20,3000};
    const u32 x=0x38000,y=0x38000;
    for(int group=0;group<=1;group++)for(unsigned k=0;k<7;k++)for(unsigned d=0;d<4;d++){
        reset(group);const unsigned cx[]={4,3,2,3},cy[]={3,2,3,4};int tx,ty;
        assert(avp_amp_dev_spawn_cell_r898(k,x,y,d*0x40000000u,&tx,&ty));
        assert(tx==(int)cx[d]&&ty==(int)cy[d]);
        assert(avp_amp_dev_spawn_enemy_r898(k,x,y,d*0x40000000u));
        unsigned slot=collmap[cy[d]*64+cx[d]];assert(slot&&slot<=AVP_NUM_AMPS);AvpAmp *a=&amp_data[slot-1];
        assert(a->mode&&a->creature==creatures[k]);assert(a->energy==(group&&k!=6?100:(int)retail[k]));
        assert((u32)a->xpos==(cx[d]<<16)+32768u&&(u32)a->ypos==(cy[d]<<16)+32768u);
        assert(avp_amp_dev_spawn_enemy_r898(k,x,y,d*0x40000000u));
        assert(collmap[cy[d]*64+cx[d]]==slot);
        unsigned stacked=0;
        for(unsigned i=0;i<AVP_NUM_AMPS;i++)
            if(amp_data[i].mode && amp_data[i].creature==creatures[k] &&
               amp_data[i].xpos==a->xpos && amp_data[i].ypos==a->ypos)++stacked;
        assert(stacked==2);
    }
    /* Cardinal facing from a noncentral location retains the player's lane.
     * Both Alien and Marine placement templates would normally recenter. */
    for(unsigned kind=0;kind<7;kind++){
        reset(0);
        assert(avp_amp_dev_spawn_enemy_r898(kind,0x3c000,0x34000,0));
        const AvpAmp *a=&amp_data[collmap[3*64+4]-1];
        assert(a->xpos==0x48000 && a->ypos==0x34000);
    }
    /* Exact corner crossings enter the diagonal tile in every quadrant. */
    for(unsigned d=0;d<4;d++){
        reset(0);
        const unsigned cx[]={4,2,2,4},cy[]={2,2,4,4};
        assert(avp_amp_dev_spawn_enemy_r898(0,x,y,0x20000000u+d*0x40000000u));
        const unsigned slot=collmap[cy[d]*64+cx[d]];
        assert(slot && slot<=AVP_NUM_AMPS);
        assert(amp_data[slot-1].xpos==(s32)((cx[d]<<16)+0x8000u));
        assert(amp_data[slot-1].ypos==(s32)((cy[d]<<16)+0x8000u));
    }
    /* Oblique off-center ray reaches the east tile before the north tile. */
    reset(0);
    assert(avp_amp_dev_spawn_enemy_r898(2,0x3c000,0x38000,0x20000000u));
    const unsigned oblique=collmap[3*64+4];
    assert(oblique && oblique<=AVP_NUM_AMPS);
    assert(amp_data[oblique-1].xpos==0x42000 && amp_data[oblique-1].ypos==0x32000);
    /* The facing tile may contain solid geometry, a pickup and an occupant. */
    reset(0);
    fullbits[1]=AVP_WB_SOLID;
    cells[(3*8+3)*8+2]=1;
    cells[(3*8+4)*8]=1;
    cells[(3*8+4)*8+5]=0;
    objmap[3*128+4*2+1]=1;
    collmap[3*64+4]=0xffffu;
    u8 before[sizeof cells];memcpy(before,cells,sizeof before);
    assert(avp_amp_dev_spawn_enemy_r898(2,0x3c000,0x38000,0x20000000u));
    assert(memcmp(before,cells,sizeof before)==0);
    assert(objmap[3*128+4*2+1]==1);
    for(unsigned i=0;i<AVP_NUM_AMPS;i++)
        if(amp_data[i].mode && amp_data[i].xpos==0x42000 && amp_data[i].ypos==0x32000)
            amp_setgrid(&amp_data[i]);
    assert(collmap[3*64+4]==0xffffu);
    assert(!avp_amp_dev_spawn_enemy_r898(7,x,y,0));
    assert(!avp_amp_dev_spawn_enemy_r898(0,0x78000,y,0));
    reset(0);
    unsigned count=0;
    while(count<AVP_NUM_AMPS && avp_amp_dev_spawn_enemy_r898(0,x,y,0))++count;
    assert(count>1);
    assert(!avp_amp_dev_spawn_enemy_r898(0,x,y,0));
    puts("PASS native AMP spawn: all seven actors, facing rays, stacking and occupied solid-cell preservation");
    return 0;
}
