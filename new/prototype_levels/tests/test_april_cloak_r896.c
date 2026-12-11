/* Original April cloak and decloak mode tests against projected shared AMP. */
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

static void invoke(unsigned pc){
    m68k_set_reg(M68K_REG_SR,0x2700);m68k_set_reg(M68K_REG_SP,0x1ff000);m68k_write_memory_32(0x1ff000,STOP);
    m68k_set_reg(M68K_REG_A0,RECORD);m68k_set_reg(M68K_REG_PC,pc);
    for(unsigned i=0;i<100;i++){
        unsigned cur=m68k_get_reg(NULL,M68K_REG_PC);
        if(cur==STOP){++calls;return;}
        assert(cur>=BIAS&&cur-BIAS<sizeof rom);m68k_execute(1);
    }assert(0);
}
static AvpAmp *spawn(int group,int choice){
    avp_april_access_mode_r878(group);avp_prototype_actor_request_r884(choice);InitAMPs();reset_free_list();
    AvpAmp *a=amp_req();*a=(AvpAmp){0};a->creature=AC_PREDATOR;a->mode=chase_player;
    a->animseq=AS_RUN;a->xpos=0x208000;a->ypos=0x208000;a->energy=a->oldenergy=100;
    amp_setgrid(a);return a;
}
static void compare(int group,int choice,int appearing,unsigned seed){
    AvpAmp *a=spawn(group,choice);assert(avp_prototype_actor_group_r884()==1);
    unsigned start=appearing?0x80597c:0x805958,entry=appearing?0x80fc2c:0x80fbf2;
    unsigned count=appearing?7:18;
    a->animseq=appearing?AS_HIDDEN:AS_RUN;a->animframe=appearing?6:seed;
    a->flags=(u16)(0x21u|seed*0x100u);a->xvector=17;a->yvector=-12345;
    unsigned grid=collmap[32*AVP_AMP_GRID_W+32];assert(grid);
    memset(ram+RECORD,0,48);m68k_write_memory_32(RECORD,a->xpos);m68k_write_memory_32(RECORD+4,a->ypos);
    m68k_write_memory_32(RECORD+8,entry);m68k_write_memory_16(RECORD+12,AC_PREDATOR);
    m68k_write_memory_16(RECORD+14,AS_FIGHT1);m68k_write_memory_16(RECORD+16,appearing?6:0);
    m68k_write_memory_32(RECORD+20,start);m68k_write_memory_32(RECORD+30,(unsigned)a->xvector);m68k_write_memory_32(RECORD+34,(unsigned)a->yvector);
    m68k_write_memory_16(RECORD+38,a->energy);m68k_write_memory_16(RECORD+40,a->oldenergy);m68k_write_memory_16(RECORD+42,a->flags);
    for(unsigned i=0;i<count;i++){
        invoke(entry);
        if(!i){if(appearing)amp_appear(a);else amp_invisible(a);}else a->mode(a);
        assert(a->animseq==m68k_read_memory_16(RECORD+14));assert(a->animframe==m68k_read_memory_16(RECORD+16));
        assert(a->timer==(s32)((m68k_read_memory_32(RECORD+20)-start)/2));
        assert(a->mode==(m68k_read_memory_32(RECORD+8)==entry?(appearing?amp_appear_frames:amp_invisible_frames):chase_player));
        assert(a->flags==m68k_read_memory_16(RECORD+42));assert((unsigned)a->xvector==m68k_read_memory_32(RECORD+30));assert((unsigned)a->yvector==m68k_read_memory_32(RECORD+34));
        assert(a->xpos==0x208000&&a->ypos==0x208000&&a->energy==100&&a->oldenergy==100);
        assert(collmap[32*AVP_AMP_GRID_W+32]==grid);
    }
}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();avp_amp_bind_retail_source_templates_and_random();
    for(int group=1;group<4;group++)for(int choice=0;choice<3;choice++){
        spawn(group,choice);if(avp_prototype_actor_group_r884()!=1)continue;
        for(unsigned seed=0;seed<8;seed++)for(int appearing=0;appearing<2;appearing++)compare(group,choice,appearing,seed);
    }
    unsigned retail=0;
    for(int group=0;group<4;group++)for(int choice=0;choice<3;choice++){
        AvpAmp *a=spawn(group,choice);if(avp_prototype_actor_group_r884()==1)continue;
        amp_invisible(a);unsigned i=0;while(a->mode==amp_invisible_frames&&i++<32)a->mode(a);
        assert(a->mode==amp_pred_hold&&a->animseq==AS_HIDDEN&&a->yvector>=20&&a->yvector<=83);
        assert(!collmap[32*AVP_AMP_GRID_W+32]);amp_appear(a);i=0;while(a->mode==amp_appear_frames&&i++<32)a->mode(a);
        assert(a->mode==chase_player&&a->animseq==AS_RUN&&a->timer==0);++retail;
    }
    printf("PASS: %u original April cloak/decloak routine calls; frame, mode, timer cursor, flags, vectors, health, grid retention; %u retail isolation cases\n",calls,retail);return 0;
}
