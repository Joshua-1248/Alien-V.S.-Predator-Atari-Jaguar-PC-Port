/* Isolated original ranged selection and roar sequence vs the projected engine. */
#include <assert.h>
#include <stdio.h>
#include "../../../src/game/amp.c"
#include "m68k.h"
#define BIAS 0x802000u
#define STOP 0x1000u
#define RECORD 0x100000u
static unsigned char rom[0x1fe000],ram[0x200000];
static unsigned beam0,beam1,rng0,rng1,clear,br,rr,lr,counts[7],calls,roars;
static unsigned read8(unsigned a){a&=0xffffffu;return a<sizeof ram?ram[a]:a>=BIAS&&a-BIAS<sizeof rom?rom[a-BIAS]:0;}
unsigned m68k_read_memory_8(unsigned a){return read8(a);}
unsigned m68k_read_memory_16(unsigned a){if(a==0xf00004){++br;return beam0;}return read8(a)*256u+read8(a+1);}
unsigned m68k_read_memory_32(unsigned a){if(a==0xf00004){++br;return (beam0<<16)|beam1;}return (m68k_read_memory_16(a)<<16)|m68k_read_memory_16(a+2);}
void m68k_write_memory_8(unsigned a,unsigned v){assert(a<sizeof ram);ram[a]=(unsigned char)v;}
void m68k_write_memory_16(unsigned a,unsigned v){m68k_write_memory_8(a,v>>8);m68k_write_memory_8(a+1,v);}
void m68k_write_memory_32(unsigned a,unsigned v){m68k_write_memory_16(a,v>>16);m68k_write_memory_16(a+2,v);}
unsigned m68k_read_disassembler_16(unsigned a){return m68k_read_memory_16(a);}
unsigned m68k_read_disassembler_32(unsigned a){return m68k_read_memory_32(a);}
int jagm_int_ack(int level){(void)level;return M68K_INT_ACK_AUTOVECTOR;}
static u32 sample_beam(void){return br++?beam1:beam0;}
static u16 sample_rng(void){return (u16)(rr++?rng1:rng0);}
static int sample_los(const AvpAmp *a){(void)a;++lr;return (int)clear;}
static void stub_return(unsigned value){unsigned sp=m68k_get_reg(NULL,M68K_REG_SP);m68k_set_reg(M68K_REG_D0,value);m68k_set_reg(M68K_REG_PC,m68k_read_memory_32(sp));m68k_set_reg(M68K_REG_SP,sp+4);}
static int invoke(unsigned addr,int choice){
    m68k_set_reg(M68K_REG_SR,0x2700);m68k_set_reg(M68K_REG_SP,0x1ff000);m68k_write_memory_32(0x1ff000,STOP);
    m68k_set_reg(M68K_REG_A0,RECORD);m68k_set_reg(M68K_REG_PC,addr);
    for(unsigned i=0;i<2000;i++){
        unsigned pc=m68k_get_reg(NULL,M68K_REG_PC);
        if(choice){switch(pc){case 0x80eb2a:return R895_NONE;case 0x80fb88:return R895_ROAR;case 0x80f93c:return R895_BOLT;case 0x80fbf2:return R895_CLOAK;case 0x80f524:return R895_DISC;case 0x80f6a6:return R895_FLAME;case 0x80fa1c:return R895_CROUCH;}}
        if(pc==STOP){assert(!choice);return 0;}
        if(pc==0x80aa14){stub_return(sample_rng());continue;}
        if(pc==0x80b70c){stub_return(sample_los(NULL)?0:1);continue;}
        assert(pc>=BIAS&&pc-BIAS<sizeof rom);m68k_execute(1);
    }assert(0);return 0;
}
static void compare(unsigned creature,int dx,int dy,int frac,unsigned hidden,unsigned busy,unsigned flag){
    AvpAmp a={0};a.creature=(u16)creature;a.animseq=hidden?AS_HIDDEN:AS_RUN;a.flags=(u16)(flag?0x0200:0);a.xpos=0x208000+frac;a.ypos=0x208000+frac;
    x_pos=(u32)(0x208000+dx);y_pos=(u32)(0x208000+dy);
    memset(ram+RECORD,0,48);m68k_write_memory_32(RECORD,a.xpos);m68k_write_memory_32(RECORD+4,a.ypos);m68k_write_memory_16(RECORD+12,creature);m68k_write_memory_16(RECORD+14,a.animseq);m68k_write_memory_16(RECORD+42,a.flags);m68k_write_memory_16(0x27364,busy);m68k_write_memory_32(0x2737a,x_pos);m68k_write_memory_32(0x2737e,y_pos);
    br=rr=lr=0;int expected=invoke(0x80e97c,1);unsigned b=br,r=rr,l=lr;
    br=rr=lr=0;int actual=april_ranged_choice_r895(&a,busy,sample_beam,sample_rng,sample_los);
    if(actual!=expected||br!=b||rr!=r||lr!=l)fprintf(stderr,"type=%u dx=%d dy=%d frac=%d hidden=%u busy=%u flag=%u beam=%u/%u rng=%u/%u los=%u expected=%d actual=%d reads=%u/%u,%u/%u,%u/%u\n",creature,dx,dy,frac,hidden,busy,flag,beam0,beam1,rng0,rng1,clear,expected,actual,b,br,r,rr,l,lr);
    assert(actual==expected&&br==b&&rr==r&&lr==l);++counts[actual];++calls;
}
static void roar_test(void){
    avp_april_access_mode_r878(1);avp_prototype_actor_request_r884(0);InitAMPs();reset_free_list();
    AvpAmp *a=amp_req();*a=(AvpAmp){0};a->creature=AC_PREDATOR;a->animseq=AS_RUN;a->mode=chase_player;
    beam_counter=2;discflag=0;assert(amp_ranged_predator(a));
    memset(ram+RECORD,0,48);m68k_write_memory_32(RECORD+8,0x80fb88);m68k_write_memory_16(RECORD+14,7);m68k_write_memory_32(RECORD+20,0x80593e);
    for(unsigned i=0;i<13;i++){invoke(0x80fb88,0);++roars;assert(a->animframe==m68k_read_memory_16(RECORD+16));assert(a->animseq==m68k_read_memory_16(RECORD+14));if(i<12){assert(a->mode==amp_roar);a->mode(a);}else assert(a->mode==chase_player);}
    /* Explicit Retail actor choice in April must retain the old roar table. */
    avp_prototype_actor_request_r884(1);InitAMPs();reset_free_list();a=amp_req();*a=(AvpAmp){0};a->creature=AC_PREDATOR;a->timer=4;amp_roar(a);assert(a->animframe==2);
}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();avp_amp_bind_retail_source_templates_and_random();
    int d[]={0,256*512,576*512,768*512-1,768*512,768*512+1,-768*512,-768*512-1,900*512};
    unsigned beams[]={0,2,10,31};
    for(unsigned type=AC_PREDATOR;type<=AC_HUMAN;type++)for(unsigned hidden=0;hidden<2;hidden++)for(unsigned busy=0;busy<2;busy++)for(unsigned flag=0;flag<2;flag++)for(unsigned b=0;b<4;b++)for(beam1=0;beam1<2;beam1++)for(rng0=0;rng0<8;rng0++)for(rng1=0;rng1<4;rng1++)for(clear=0;clear<2;clear++)for(unsigned k=0;k<9;k++)for(int frac=0;frac<=511;frac+=511){beam0=beams[b];compare(type,d[k],d[8-k],frac,hidden,busy,flag);}
    roar_test();for(unsigned i=0;i<7;i++)assert(counts[i]);printf("PASS: %u original ranged decision branches and read ordering; %u original roar ticks; choices",calls,roars);for(unsigned i=0;i<7;i++)printf(" %u",counts[i]);puts("; retail roar isolation");return 0;
}
