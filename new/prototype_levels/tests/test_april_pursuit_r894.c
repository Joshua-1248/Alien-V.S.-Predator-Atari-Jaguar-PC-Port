/* Original April 68000 pursuit prefix versus the actual projected AMP handlers.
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
/* SafePos is stubbed to SAFE; compare the original prefix up to later attack selection. */
static unsigned prefix(void){
    m68k_set_reg(M68K_REG_SR,0x2700);m68k_set_reg(M68K_REG_SP,0x1ff000);m68k_write_memory_32(0x1ff000,STOP);
    m68k_set_reg(M68K_REG_A0,RECORD);m68k_set_reg(M68K_REG_PC,0x80e776);
    for(unsigned i=0;i<2000;i++){
        unsigned pc=m68k_get_reg(NULL,M68K_REG_PC);
        if(pc==STOP||pc==0x80e89c){calls++;return pc;}
        if(pc==0x80b914){unsigned sp=m68k_get_reg(NULL,M68K_REG_SP);m68k_set_reg(M68K_REG_D0,0);m68k_set_reg(M68K_REG_PC,m68k_read_memory_32(sp));m68k_set_reg(M68K_REG_SP,sp+4);continue;}
        assert(pc>=BIAS&&pc-BIAS<sizeof rom);m68k_execute(1);
    }assert(0);return 0;
}
static AvpAmp *spawn(unsigned def,int group,int choice){
    avp_april_access_mode_r878(group);avp_prototype_actor_request_r884(choice);InitAMPs();reset_free_list();
    AvpAmp *a=amp_req();*a=(AvpAmp){0};AvpAmpPlacement p={0x2080,0x2080,(u16)def};apply_template(a,&p);return a;
}
static void compare(unsigned def,int dx,int dy,int frac,int timer,int wound){
    AvpAmp *a=spawn(def,1,0);a->xpos+=frac;a->ypos+=frac;a->timer=timer;a->oldenergy=100;a->energy=wound?99:100;
    x_pos=(u32)(0x208000+dx);y_pos=(u32)(0x208000+dy);
    memset(ram+RECORD,0,48);m68k_write_memory_32(RECORD,a->xpos);m68k_write_memory_32(RECORD+4,a->ypos);
    m68k_write_memory_32(RECORD+8,0x80e6e6);m68k_write_memory_16(RECORD+12,a->creature);m68k_write_memory_16(RECORD+14,3);
    m68k_write_memory_16(RECORD+20,timer);m68k_write_memory_16(RECORD+38,a->energy);m68k_write_memory_16(RECORD+40,a->oldenergy);
    m68k_write_memory_32(0x2737a,x_pos);m68k_write_memory_32(0x2737e,y_pos);
    unsigned result=prefix();int proceed=april_pursuit_preflight_r894(a);
    assert(proceed==(result==0x80e89c));assert((u16)a->timer==m68k_read_memory_16(RECORD+20));
    if(m68k_read_memory_32(RECORD+8)==0x80fbd2){assert(a->mode==amp_recover&&a->animseq==AS_KNOCKBACK&&a->animframe==0);}
    else assert(a->mode==chase_player);
}
static int observed;
static void observer(AvpAmp *a){observed=a->oldenergy;--a->energy;}
static int enter(void *ctx,const AvpAmp *a,unsigned i){(void)ctx;(void)a;(void)i;return 1;}
static int leave(void *ctx){(void)ctx;return 1;}
static int acid(void *ctx,const AvpAmp *a){(void)ctx;(void)a;return 0;}
static void dispatch_test(int group,int choice,int mp){
    AvpAmp *a=spawn(1,group,choice);int april=avp_prototype_actor_group_r884()==1;
    a->mode=observer;a->oldenergy=100;a->energy=90;entime=0;observed=-1;
    if(mp){int ctx=1;assert(avp_mp_amp_native_update_scoped(&ctx,enter,leave,acid,0));}else UpdateAMPs();
    assert(observed==(april?100:90));assert(a->energy==89);assert(a->oldenergy==(april?89:90));
}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();avp_amp_bind_retail_source_templates_and_random();
    int offsets[]={0,1152*512,1152*512+1,-1152*512,-1152*512-1,1152*512-1,-1152*512+1};unsigned defs[]={0,1,2,4,5};
    for(unsigned d=0;d<5;d++)for(unsigned x=0;x<7;x++)for(unsigned y=0;y<7;y++)for(int frac=0;frac<=511;frac+=511)for(int timer=0;timer<2;timer++)for(int wound=0;wound<2;wound++)compare(defs[d],offsets[x],offsets[y],frac,timer,wound);
    for(int group=0;group<4;group++)for(int choice=0;choice<3;choice++)for(int mp=0;mp<2;mp++)dispatch_test(group,choice,mp);
    for(int group=0;group<4;group++)for(int choice=0;choice<3;choice++){AvpAmp *a=spawn(1,group,choice);a->energy=99;a->oldenergy=100;x_pos=a->xpos;y_pos=a->ypos;chase_player(a);assert(a->mode==amp_recover);assert(a->timer==(avp_prototype_actor_group_r884()==1?5:2));}
    printf("PASS: %u original April safe-position pursuit prefixes; range, fractions, Marine cadence and recoil; 24 single/multiplayer dispatcher checks; 12 live chase recovery checks\n",calls);return 0;
}
