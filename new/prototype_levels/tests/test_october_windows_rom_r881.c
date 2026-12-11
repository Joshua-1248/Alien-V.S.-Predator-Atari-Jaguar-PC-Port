/* Exhaustive original October global window controller vs shared native door machine. */
#include "doors.h"
#include "amp.h"
#include "avp_runtime.h"
#include "hud_message.h"
#include "joypad.h"
#include "player.h"
#include "m68k.h"
#include "../../multiplayer/local_mp_doors_native.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BASE 0x800000u
#define MAP 0x12400u
#define STOP 0x1000u
#define SIZE 512u
static unsigned char rom[819200],ram[0x200000],pcmap[SIZE];
static unsigned calls,checks;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s (calls=%u pc=%x)\n",__LINE__,#x,calls,m68k_get_reg(NULL,M68K_REG_PC));exit(1);}checks++;}while(0)
static uint8_t read8(unsigned a){a&=0xffffffu;return a<sizeof ram?ram[a]:a>=BASE&&a-BASE<sizeof rom?rom[a-BASE]:0;}
unsigned m68k_read_memory_8(unsigned a){return read8(a);}
unsigned m68k_read_memory_16(unsigned a){return read8(a)*256u+read8(a+1);}
unsigned m68k_read_memory_32(unsigned a){return (m68k_read_memory_16(a)<<16)|m68k_read_memory_16(a+2);}
void m68k_write_memory_8(unsigned a,unsigned v){CHECK(a<sizeof ram);ram[a]=(uint8_t)v;}
void m68k_write_memory_16(unsigned a,unsigned v){m68k_write_memory_8(a,v>>8);m68k_write_memory_8(a+1,v);}
void m68k_write_memory_32(unsigned a,unsigned v){m68k_write_memory_16(a,v>>16);m68k_write_memory_16(a+2,v);}
unsigned m68k_read_disassembler_16(unsigned a){return m68k_read_memory_16(a);}
unsigned m68k_read_disassembler_32(unsigned a){return m68k_read_memory_32(a);}
int jagm_int_ack(int level){(void)level;return M68K_INT_ACK_AUTOVECTOR;}
static const AvpRuntimeOps ops={0};const AvpRuntimeOps *avp_runtime_ops(void){return &ops;}
u32 new_pos,levfx_ID,x_pos,y_pos,centre_angle; s16 player_type,cur_level,new_level; s32 new_x,new_y;
volatile u32 joy_cur=0xffffffffu,joy_edge=0xffffffffu;
u8 panel_list[AVP_MAX_PANELS];static AvpAmp amps[AVP_NUM_AMPS];AvpAmp *amp_data=amps;u16 collmap[AVP_AMP_GRID_W*AVP_AMP_GRID_H];
#define MSG(n) const AvpHudMessageStep avp_msg_##n[]={{0,{0,0,0}}}
MSG(pressure);MSG(notsecure);MSG(airlocked);MSG(jammed);MSG(jlift);MSG(escape);MSG(access_denied);
void avp_hudmsg_queue(const AvpHudMessageStep *p){(void)p;} void avp_hudmsg_set_access_code(unsigned n){(void)n;} u32 DoEffect(unsigned id){return id;}
extern void avp_doors_set_april_prototype_r876(int enabled);
extern unsigned avp_doors_dev_open_all(void);
static void invoke(int press){
    m68k_set_reg(M68K_REG_SR,0x2700);m68k_set_reg(M68K_REG_SP,0x1ff000);
    m68k_set_reg(M68K_REG_D0,press?1u<<25:0);m68k_set_reg(M68K_REG_PC,BASE+0x38e4u);
    for(unsigned i=0;i<128;i++){
        unsigned p=m68k_get_reg(NULL,M68K_REG_PC);
        if(p==BASE+0x3924u){calls++;return;}
        CHECK(p>=BASE+0x38e4u&&p<BASE+0x3924u);m68k_execute(1);
    }CHECK(0);
}
#include "../october_windows_r881.h"
int main(int argc,char **argv){
    CHECK(argc==2);FILE *f=fopen(argv[1],"rb");CHECK(f);CHECK(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);
    m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();
    const unsigned char *raw=rom+0x7dfa+6;unsigned moving=0,faces=0;
    for(unsigned c=0;c<64;c++)for(unsigned s=0;s<4;s++){
        unsigned v=raw[c*8+s];if(v==48){faces++;if(s<2)moving++;}
    }CHECK(moving==4&&faces==8);
    unsigned char base[SIZE];memcpy(base,raw,SIZE);
    for(unsigned c=0;c<64;c++)for(unsigned s=0;s<4;s++){
        unsigned v=base[c*8+s];base[c*8+s]=(unsigned char)(v==48?32:v==32?24:v==64?0:v);
    }
    avp_doors_set_april_prototype_r876(3);avp_doors_bind_maze(pcmap,8,8);avp_doors_bind_level_meta(NULL,0);avp_doors_bind_panel_ids(NULL);cur_level=1;player_type=PT_HUMAN;
    memcpy(pcmap,base,SIZE);InitDoors();AvpMpDoorEngineState seed;CHECK(avp_mp_doors_native_capture(&seed));
    for(int mp=0;mp<2;mp++)for(unsigned initial=0;initial<=52;initial+=4)for(unsigned target=0;target<2;target++)for(unsigned press=0;press<2;press++){
        memcpy(pcmap,base,SIZE);seed.october_value_r881=(uint8_t)initial;seed.october_open_r881=(uint8_t)target;
        CHECK(avp_mp_doors_native_restore(&seed));(void)avp_october_windows_publish_r881(pcmap,8,8,initial);
        ram[0x4046]=target?255:0;m68k_write_memory_32(0x7fe1c,initial);invoke(press);
        x_pos=0x8000;y_pos=0x8000;centre_angle=0;joy_cur=joy_edge=press?~(1u<<FIRE_B):~0u;DoorKeys();
        if(mp){AvpMpDoorOccupant a[2]={{x_pos,y_pos},{x_pos,y_pos}};CHECK(avp_mp_doors_native_step_occupied(a,2,0)==0);}else MoveDoors();
        unsigned val=m68k_read_memory_32(0x7fe1c);AvpMpDoorEngineState got;CHECK(avp_mp_doors_native_capture(&got));
        CHECK(got.october_value_r881==val);CHECK(got.october_open_r881==!!ram[0x4046]);CHECK(!got.door[0].active&&!got.door[1].active);
        unsigned char expected[SIZE];memcpy(expected,base,SIZE);unsigned changes=avp_october_windows_publish_r881(expected,8,8,val);CHECK(changes==(val?4u:0u));CHECK(!memcmp(pcmap,expected,SIZE));
    }
    memcpy(pcmap,base,SIZE);InitDoors();CHECK(avp_doors_dev_open_all()==4u);CHECK(avp_doors_dev_open_all()==0u);MoveDoors();AvpMpDoorEngineState got;CHECK(avp_mp_doors_native_capture(&got));CHECK(got.october_value_r881==52&&got.october_open_r881==1);
    /* A corrupt snapshot must be rejected before changing the live scene. */
    got.october_value_r881=53;CHECK(!avp_mp_doors_native_restore(&got));CHECK(avp_mp_doors_native_capture(&got)&&got.october_value_r881==52);
    printf("PASS: %u original controller calls, %u assertions, four synchronized windows, shared SP/MP, cheat and snapshot validation\n",calls,checks);return 0;
}
