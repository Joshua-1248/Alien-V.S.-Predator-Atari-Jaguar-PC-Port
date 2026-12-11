/* Compare the actual August 1993 ROM door routines with the shared PC door
 * machine. Only sound hardware is bypassed. No alternate gameplay loop. */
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
#define SIZE 32768u
static unsigned char rom[1635476],ram[0x200000],pcmap[SIZE];
static unsigned calls,checks,doors,faces;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s (face=%u calls=%u pc=%x)\n",__LINE__,#x,faces,calls,m68k_get_reg(NULL,M68K_REG_PC));exit(1);}checks++;}while(0)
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
static void invoke(int press){
    m68k_set_reg(M68K_REG_SR,0x2700);m68k_set_reg(M68K_REG_SP,0x1ff000);m68k_write_memory_32(0x1ff000,STOP);
    m68k_set_reg(M68K_REG_D0,press?1u<<25:0);m68k_set_reg(M68K_REG_D5,0);m68k_set_reg(M68K_REG_PC,BASE+0x30102u);
    for(unsigned i=0;i<4096;i++){
        unsigned p=m68k_get_reg(NULL,M68K_REG_PC);
        if(p==STOP){calls++;return;}
        if(p==BASE+0x2dd54u){unsigned sp=m68k_get_reg(NULL,M68K_REG_SP);m68k_set_reg(M68K_REG_PC,m68k_read_memory_32(sp));m68k_set_reg(M68K_REG_SP,sp+4);continue;}
        CHECK(p>=BASE&&p-BASE<sizeof rom);m68k_execute(1);
    }CHECK(0);
}
static void pose(unsigned cell,unsigned side){
    static const unsigned ang[]={0x80000000u,0x40000000u,0u,0xc0000000u};
    x_pos=(cell%64u<<16)|(side==0?0x1000u:side==2?0xf000u:0x8000u);
    y_pos=(cell/64u<<16)|(side==1?0x1000u:side==3?0xf000u:0x8000u);centre_angle=ang[side];new_pos=cell*8u;
    m68k_write_memory_32(0x7f9b0,x_pos);m68k_write_memory_32(0x7f9b4,y_pos);m68k_write_memory_32(0x7f9b8,centre_angle);
}
static void reset(void){
    memcpy(ram+MAP,rom+0x898f8+8,SIZE);memcpy(pcmap,ram+MAP,SIZE);
    /* Match R880's conversion of empty, nonblocking special surfaces. */
    for(unsigned i=0;i<SIZE;i+=8)for(unsigned s=0;s<4;s++)if(!(pcmap[i+s]&127u)||((pcmap[i+s]>>3)&15u)==12u)pcmap[i+s]=0;
    memset(ram+0x575c,0,12);InitDoors();ResetAccess();
}
static unsigned slot_count(void){return !!m68k_read_memory_32(0x575c)+!!m68k_read_memory_32(0x5762);}
static void tick(int press,int mp){
    invoke(press);joy_cur=joy_edge=press?~(1u<<FIRE_B):~0u;DoorKeys();
    if(mp){AvpMpDoorOccupant actors[2]={{x_pos,y_pos},{x_pos,y_pos}};CHECK(avp_mp_doors_native_step_occupied(actors,2,0)==0);}else MoveDoors();
    AvpMpDoorEngineState snap;CHECK(avp_mp_doors_native_capture(&snap));
    for(unsigned i=0;i<2;i++){
        unsigned a=0x575cu+i*6u,p=m68k_read_memory_32(a);CHECK(snap.door[i].active==!!p);
        if(p){CHECK(snap.door[i].offset==p-MAP);CHECK((uint8_t)snap.door[i].direction==ram[a+4]);CHECK(snap.door[i].limit==ram[a+5]);}
    }
    for(unsigned i=0;i<SIZE;i+=8){CHECK(pcmap[i+6]==ram[MAP+i+6]);CHECK(pcmap[i+7]==ram[MAP+i+7]);}
}
int main(int argc,char **argv){
    CHECK(argc==2);FILE *f=fopen(argv[1],"rb");CHECK(f);CHECK(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);
    m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();
    static const uint16_t offsets[]={6,7,14,519,0xfff8,0xfe00,8,512};
    for(unsigned i=0;i<8;i++)m68k_write_memory_16(0x56e2+2*i,offsets[i]);m68k_write_memory_16(0x7f996,64);
    avp_doors_set_april_prototype_r876(2);avp_doors_bind_maze(pcmap,64,64);avp_doors_bind_panel_ids(NULL);avp_doors_bind_level_meta(NULL,0);cur_level=1;player_type=PT_HUMAN;memset(panel_list,255,sizeof panel_list);
    const unsigned char *raw=rom+0x898f8+8;
    for(unsigned c=0;c<4096;c++)for(unsigned s=0;s<4;s++){
        unsigned w=raw[c*8+s];if(!(rom[0x2b800+((w>>3)&15u)]&2u))continue;
        if(s<2)doors++;faces++;
        for(int mp=0;mp<2;mp++){
            reset();pose(c,s);tick(1,mp);CHECK(slot_count()>0);unsigned k=0;while(slot_count()&&k++<40)tick(0,mp);CHECK(!slot_count());
            tick(1,mp);k=0;while(slot_count()&&k++<40)tick(0,mp);CHECK(!slot_count());
            reset();pose(c,s);tick(1,mp);tick(0,mp);tick(1,mp);k=0;while(slot_count()&&k++<40)tick(0,mp);CHECK(!slot_count());
        }
    }
    CHECK(doors==98);CHECK(faces==196);
    /* The retail obstruction check must still reverse a closing door. */
    avp_doors_set_april_prototype_r876(0);memset(pcmap,0,sizeof pcmap);InitDoors();unsigned c=10*64+10;pcmap[c*8]=32;pcmap[c*8+6]=16;pose(c,0);joy_edge=joy_cur=~(1u<<FIRE_B);DoorKeys();MoveDoors();CHECK(pcmap[c*8+6]==20);
    printf("PASS: %u canonical doors, %u faces, SP and MP, %u ROM calls, %u checks, retail obstruction retained\n",doors,faces,calls,checks);return 0;
}
