/* Original April 68000 attack mode versus the actual projected AMP handlers.
 * Run against the privately supplied ROM; no ROM bytes are packaged. */
#include <assert.h>
#include <stdio.h>
#include "../../../src/game/amp.c"
#include "m68k.h"
#define BIAS 0x802000u
#define STOP 0x1000u
#define RECORD 0x100000u
static unsigned char rom[0x1fe000],ram[0x200000];
static unsigned calls;
static unsigned read8(unsigned a){a&=0xffffffu;return a<sizeof ram?ram[a]:a>=BIAS&&a-BIAS<sizeof rom?rom[a-BIAS]:0;}
unsigned m68k_read_memory_8(unsigned a){return read8(a);}
unsigned m68k_read_memory_16(unsigned a){return read8(a)*256u+read8(a+1);}
unsigned m68k_read_memory_32(unsigned a){return (m68k_read_memory_16(a)<<16)|m68k_read_memory_16(a+2);}
void m68k_write_memory_8(unsigned a,unsigned v){assert(a<sizeof ram);ram[a]=(unsigned char)v;}
void m68k_write_memory_16(unsigned a,unsigned v){m68k_write_memory_8(a,v>>8);m68k_write_memory_8(a+1,v);}
void m68k_write_memory_32(unsigned a,unsigned v){m68k_write_memory_16(a,v>>16);m68k_write_memory_16(a+2,v);}
unsigned m68k_read_disassembler_16(unsigned a){return m68k_read_memory_16(a);}
unsigned m68k_read_disassembler_32(unsigned a){return m68k_read_memory_32(a);}
int jagm_int_ack(int level){(void)level;return M68K_INT_ACK_AUTOVECTOR;}
static void invoke(unsigned addr){
    m68k_set_reg(M68K_REG_SR,0x2700);m68k_set_reg(M68K_REG_SP,0x1ff000);m68k_write_memory_32(0x1ff000,STOP);
    m68k_set_reg(M68K_REG_A0,RECORD);m68k_set_reg(M68K_REG_PC,addr);
    for(unsigned i=0;i<2000;i++){unsigned pc=m68k_get_reg(NULL,M68K_REG_PC);if(pc==STOP){calls++;return;}assert(pc>=BIAS&&pc-BIAS<sizeof rom);m68k_execute(1);}assert(0);
}
static void compare(unsigned def,int group,int choice,int dx,int dy,unsigned fraction){
    avp_april_access_mode_r878(group);avp_prototype_actor_request_r884(choice);InitAMPs();
    AvpAmp *a=&amp_data[0];AvpAmpPlacement p={0x380,0x380,(u16)def};apply_template(a,&p);
    assert(avp_prototype_actor_group_r884()==1);a->xpos=0x38000+(s32)fraction;a->ypos=0x38000+(s32)fraction;
    x_pos=(u32)(0x38000+dx);y_pos=(u32)(0x38000+dy);player_energy=1000;
    a->animseq=AS_FIGHT1;a->animframe=0;a->timer=0;a->ldir=0;
    memset(ram+RECORD,0,48);m68k_write_memory_32(RECORD,a->xpos);m68k_write_memory_32(RECORD+4,a->ypos);
    unsigned entry=def==5?0x80f332:0x80fa1c,seq=def==5?0x803d08:0x803d1a;
    m68k_write_memory_32(RECORD+8,entry);m68k_write_memory_16(RECORD+12,def);m68k_write_memory_16(RECORD+14,6);
    m68k_write_memory_32(RECORD+20,seq);m68k_write_memory_16(RECORD+38,100);m68k_write_memory_16(RECORD+40,100);
    m68k_write_memory_32(0x2737a,x_pos);m68k_write_memory_32(0x2737e,y_pos);m68k_write_memory_16(0x27360,1000);
    for(unsigned i=0;i<9;i++){
        invoke(entry);if(def==5)amp_crawlfight(a);else amp_crouch_fire(a);
        assert((u16)player_energy==m68k_read_memory_16(0x27360));assert(a->animframe==m68k_read_memory_16(RECORD+16));
        assert(a->animseq==(i<8?AS_FIGHT1:AS_STAND));
        if(i==8){assert(a->mode==chase_player);assert(m68k_read_memory_32(RECORD+8)==0x80e6e6);if(def==5)assert(a->timer==20&&m68k_read_memory_16(RECORD+20)==20);}
        else assert(m68k_read_memory_32(RECORD+8)==entry);
    }
}
static void retail(int group,int choice){
    avp_april_access_mode_r878(group);avp_prototype_actor_request_r884(choice);InitAMPs();
    assert(avp_prototype_actor_group_r884()==0);AvpAmp *a=&amp_data[0];AvpAmpPlacement p={0x380,0x380,2};apply_template(a,&p);
    a->timer=0;player_energy=1000;for(int i=0;i<9;i++)amp_crouch_fire(a);assert(player_energy==900);
    p.def=5;apply_template(a,&p);a->ldir=0;x_pos=y_pos=0x38000;player_energy=1000;for(int i=0;i<9;i++)amp_crawlfight(a);assert(player_energy==900&&a->timer==10);
}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);
    m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();avp_amp_bind_retail_source_templates_and_random();
    int offsets[]={0,65*512,65*512+1,-65*512,-65*512-1};
    for(int group=1;group<=3;group++)for(unsigned i=0;i<5;i++)for(unsigned j=0;j<5;j++)for(unsigned k=0;k<2;k++){
        compare(5,group,group==1?0:2,offsets[i],offsets[j],k?511:0);
    }
    for(int group=1;group<=3;group++)compare(2,group,group==1?0:2,0,0,0);
    for(int choice=0;choice<3;choice++)retail(0,choice);for(int group=1;group<=3;group++)retail(group,1);
    avp_april_access_mode_r878(1);avp_prototype_actor_request_r884(0);InitAMPs();AvpAmp *a=&amp_data[0];AvpAmpPlacement p={0x380,0x380,2};apply_template(a,&p);avp_amp_set_enemy_stat(AVP_STAT_MARINE,AVP_STAT_DAMAGE,8);player_energy=1000;for(int i=0;i<9;i++)amp_crouch_fire(a);assert(player_energy==980);
    p.def=5;apply_template(a,&p);x_pos=y_pos=0x38000;player_energy=1000;avp_amp_set_enemy_stat(AVP_STAT_CRAWLER,AVP_STAT_DAMAGE,8);for(int i=0;i<9;i++)amp_crawlfight(a);assert(player_energy==984);
    printf("PASS: %u original attack ticks; boundary and fractional-coordinate comparisons, actor-set isolation, retail attack regression, shared damage modifier\n",calls);return 0;
}
