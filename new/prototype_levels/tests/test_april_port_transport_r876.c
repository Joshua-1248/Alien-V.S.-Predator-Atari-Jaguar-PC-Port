#include "doors.h"
#include "dev_cheats.h"
#include "amp.h"
#include "avp_runtime.h"
#include "hud_message.h"
#include "joypad.h"
#include "player.h"
#include "avp_sfx_ids.h"
#include <stdio.h>
#include <string.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
static unsigned tests,denied,code,out_sound;
static const AvpHudMessageStep *notice;
static void sfx(void *u,unsigned id){(void)u;out_sound=id;}
static const AvpRuntimeOps ops={.play_sfx=sfx};
const AvpRuntimeOps *avp_runtime_ops(void){return &ops;}
u32 new_pos,levfx_ID,x_pos,y_pos,centre_angle;
s16 player_type,cur_level,new_level;
s32 new_x,new_y;
volatile u32 joy_cur=0xffffffffu,joy_edge=0xffffffffu;
u8 panel_list[AVP_MAX_PANELS];
static AvpAmp amps[AVP_NUM_AMPS];
AvpAmp *amp_data=amps;
u16 collmap[AVP_AMP_GRID_W*AVP_AMP_GRID_H];
const AvpHudMessageStep avp_msg_pressure[]={{0,{0,0,0}}};
const AvpHudMessageStep avp_msg_notsecure[]={{0,{0,0,0}}};
const AvpHudMessageStep avp_msg_airlocked[]={{0,{0,0,0}}};
const AvpHudMessageStep avp_msg_jammed[]={{0,{0,0,0}}};
const AvpHudMessageStep avp_msg_jlift[]={{0,{0,0,0}}};
const AvpHudMessageStep avp_msg_escape[]={{0,{0,0,0}}};
const AvpHudMessageStep avp_msg_access_denied[]={{0,{0,0,0}}};
void avp_hudmsg_queue(const AvpHudMessageStep *p){notice=p;if(p==avp_msg_access_denied)++denied;}
void avp_hudmsg_set_access_code(unsigned n){code=n;}
u32 DoEffect(unsigned id){return id;}
#define CHECK(v) do{if(!(v)){fprintf(stderr,"R876 FAIL line %u: %s\n",(unsigned)__LINE__,#v);return 1;}++tests;}while(0)
#include "../prototype_levels_r873.h"
#include "../prototype_transport_r876.h"
#include "../prototype_access_r878.h"
extern void avp_doors_set_april_prototype_r876(int enabled);
static void face(unsigned off){
    static const u32 angles[]={0x80000000u,0x40000000u,0u,0xc0000000u};
    unsigned c=off/8u; x_pos=(c%64u<<16)|0x4567u;y_pos=(c/64u<<16)|0x6789u;
    centre_angle=angles[off%8u];new_pos=0; /* stale deliberately: native uses player cell */
    new_level=0;new_x=-1;new_y=-1;lift_key=0;joy_cur=joy_edge=~(1u<<FIRE_B);notice=NULL;
}
int main(int argc,char **argv){
    CHECK(argc==2);AvpProtoLevelR873 *p=malloc(sizeof *p);CHECK(p);
    static AvpDoorExitEntry exits[103];static AvpDoorAccessEntry access[156];
    static AvpDoorLevelMeta meta[12];static AvpDoorInterlockEntry locks[2];
    static u8 maze[32768];unsigned lifts=0,ducts=0,airlocks=0,blocked=0;
    avp_doors_set_april_prototype_r876(1);avp_doors_bind_maze(maze,64,64);avp_doors_bind_panel_ids(NULL);
    for(unsigned lv=1;lv<=12;lv++){
        CHECK(avp_proto_load_april_r873(argv[1],lv,p));cur_level=(s16)lv;
        memcpy(maze,p->maze+8,sizeof maze);memset(panel_list,0xff,sizeof panel_list);
        for(unsigned i=0;i<AVP_MAX_PANELS;i++)panel_list[i]=p->lut[i+1];
        for(unsigned i=0;i<p->exit_count;i++){const u8 *r=p->exits+8*i;exits[i]=(AvpDoorExitEntry){avp_proto_be16_r873(r),avp_proto_be16_r873(r+2),avp_proto_be16_r873(r+4),avp_proto_be16_r873(r+6)};}
        for(unsigned i=0;i<p->access_count;i++){const u8 *r=p->access+4*i;access[i]=(AvpDoorAccessEntry){avp_proto_be16_r873(r),(s16)avp_proto_be16_r873(r+2)};}
        unsigned n=0;for(unsigned i=0;i<sizeof avp_april_interlocks_r876/sizeof avp_april_interlocks_r876[0];i++){
            const AvpAprilInterlockR876 *a=avp_april_interlocks_r876+i;if(a->level==lv)locks[n++]=(AvpDoorInterlockEntry){(u16)a->door,a->required,a->count};
        }
        meta[lv-1]=(AvpDoorLevelMeta){access,p->access_count,exits,p->exit_count,locks,n};
        avp_doors_bind_level_meta(meta,12);InitDoors();ResetAccess();
        for(unsigned i=0;i<p->exit_count;i++){
            const AvpDoorExitEntry *e=&exits[i];unsigned off=e->panel_offset,wall=maze[off],f=off;
            unsigned cell=off/8u,side=off%8u;
            if(wall==64){
                unsigned found=0;for(unsigned s=0;s<4;s++){
                    unsigned c=maze[cell*8+s]&127u,marker=0;
                    if(c&&panel_list[c-1]==9&&avp_april_lift_marker_r876(maze,sizeof maze,cell,s,&marker)&&marker==off){f=cell*8+s;found=1;break;}
                }CHECK(found);lifts++;
                unsigned state=avp_april_door_offset_r876(cell,side);CHECK(state<sizeof maze);u8 saved=maze[state];maze[state]=4;face(f);DoorKeys();CHECK(new_level==0);blocked++;maze[state]=saved;
            }else if(wall==6||wall==2)ducts++;
            else if(wall==40){
                unsigned state=avp_april_door_offset_r876(cell,side);const AvpDoorInterlockEntry *a=NULL;
                for(unsigned j=0;j<n;j++){if(locks[j].door_offset==state)a=&locks[j];}CHECK(a);
                for(unsigned j=0;j<a->required_count;j++){
                    unsigned o=a->required_offsets[j];u8 old=maze[o];maze[o]=4;face(f);DoorKeys();CHECK(new_level==0);blocked++;maze[o]=old;
                }airlocks++;
            }else CHECK(0);
            for(unsigned species=0;species<3;species++){
                static const s16 types[]={PT_HUMAN,PT_ALIEN,PT_PREDATOR};player_type=types[species];
                face(f);u32 a=centre_angle;DoorKeys();CHECK(new_level==e->level);CHECK((u32)new_x==((u32)e->x<<16|0x4567u));CHECK((u32)new_y==((u32)e->y<<16|0x6789u));CHECK(centre_angle==a);
            }
        }
    }
    CHECK(lifts==36&&ducts==62&&airlocks==5&&blocked==44);free(p);
    /* A regular native horizontal door with its real canonical state owner. */
    const unsigned cell=(10u*64u+10u)*8u,door=cell+14u;
    AvpDoorAccessEntry a={(u16)door,1};AvpDoorLevelMeta m={.access=&a,.access_count=1};
    cur_level=1;avp_doors_bind_level_meta(&m,1);memset(panel_list,0xff,sizeof panel_list);
    for(unsigned species=0;species<3;species++)for(unsigned req=1;req<=20;req++)for(unsigned lo=0;lo<=10;lo++)for(unsigned up=0;up<=10;up++){
        static const s16 types[]={PT_HUMAN,PT_ALIEN,PT_PREDATOR};player_type=types[species];
        memset(maze,0,sizeof maze);maze[cell+2]=0x20u;a.code=(s16)req;InitDoors();ResetAccess();InitAccess();
        CHECK(avp_april_access_set_r878((AvpAprilAccessR878){(u8)lo,(u8)up}));
        face(cell+2);denied=code=0;DoorKeys();MoveDoors();
        int allowed=avp_april_access_allows_r878(avp_april_access_get_r878(),req);
        CHECK(allowed?(maze[door]==4u&&denied==0u):(maze[door]==0u&&denied==1u&&code==avp_april_access_need_r878(req)));
    }
    for(unsigned species=0;species<3;species++)for(unsigned req=1;req<=255;req++){
        static const s16 types[]={PT_HUMAN,PT_ALIEN,PT_PREDATOR};player_type=types[species];
        memset(maze,0,sizeof maze);maze[cell+2]=0x20u;a.code=(s16)req;InitDoors();ResetAccess();InitAccess();
        avp_dev_cheats_security_99();
        CHECK(acs_level==99u&&avp_april_access_get_r878().lower==99u&&avp_april_access_get_r878().upper==99u);
        face(cell+2);denied=code=0;DoorKeys();MoveDoors();
        CHECK(req<=198u?(maze[door]==4u&&denied==0u):(maze[door]==0u&&denied==1u));
    }
    avp_doors_set_april_prototype_r876(0);CHECK(!avp_april_access_active_r878());

    player_type=PT_HUMAN;acs_level=0;avp_dev_cheats_security_99();CHECK(acs_level==99u);
    avp_dev_cheats_adjust_security(1);CHECK(acs_level==99u);avp_dev_cheats_adjust_security(-1);CHECK(acs_level==98u);
    acs_level=10;avp_dev_cheats_adjust_security(1);CHECK(acs_level==10u);
    printf("Native PC DoorKeys: %u elevator routes, %u duct routes, %u airlocks, all three characters, %u blocked cases, %u assertions PASS\n",lifts,ducts,airlocks,blocked,tests);return 0;
}
