/* Original April 68000 melee mode versus the actual projected AMP handlers.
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
static unsigned wait_calls, fight_calls, recoil_calls;
static AvpAmp *setup(unsigned def,int group,int choice,int dx,int dy,unsigned frac){
    avp_april_access_mode_r878(group);avp_prototype_actor_request_r884(choice);InitAMPs();
    AvpAmp *a=&amp_data[0];AvpAmpPlacement p={0x380,0x380,(u16)def};apply_template(a,&p);
    int pred=a->creature==AC_PREDATOR;assert(avp_prototype_actor_group_r884()==1);
    a->xpos=a->ypos=0x38000+(s32)frac;a->animseq=AS_STAND;a->animframe=0;a->timer=0;a->ldir=0;a->angle=0;
    a->mode=pred?amp_handpred:amp_handalien;x_pos=(u32)(0x38000+dx);y_pos=(u32)(0x38000+dy);player_energy=1000;
    memset(ram+RECORD,0,48);m68k_write_memory_32(RECORD,a->xpos);m68k_write_memory_32(RECORD+4,a->ypos);
    m68k_write_memory_32(RECORD+8,pred?0x80f388:0x80f1da);m68k_write_memory_16(RECORD+12,a->creature);
    m68k_write_memory_16(RECORD+14,1);m68k_write_memory_32(RECORD+30,a->xvector);
    m68k_write_memory_16(RECORD+38,100);m68k_write_memory_16(RECORD+40,100);
    m68k_write_memory_32(0x2737a,x_pos);m68k_write_memory_32(0x2737e,y_pos);m68k_write_memory_16(0x27360,1000);
    return a;
}
static void step(AvpAmp *a){
    unsigned entry=m68k_read_memory_32(RECORD+8);int pred=a->creature==AC_PREDATOR;
    unsigned w=pred?0x80f388:0x80f1da,f=pred?0x80f460:0x80f2b0;
    assert(entry==w||entry==f||entry==0x80fbd2);invoke(entry);a->mode(a);
    if(entry==w)wait_calls++;else if(entry==f)fight_calls++;else recoil_calls++;
    unsigned next=m68k_read_memory_32(RECORD+8),seq=m68k_read_memory_16(RECORD+14);
    assert((u16)player_energy==m68k_read_memory_16(0x27360));assert(a->animframe==m68k_read_memory_16(RECORD+16));
    assert(a->animseq==seq||(next==0x80fbd2&&seq==2&&a->animseq==AS_KNOCKBACK));
    assert(a->angle==m68k_read_memory_16(RECORD+18));
    if(next==w){assert(a->mode==(pred?amp_handpred:amp_handalien));assert((u32)a->timer==m68k_read_memory_32(RECORD+20));}
    else if(next==f){assert(a->mode==(pred?amp_pred_clfight:amp_alien_clfight));assert((u16)a->ldir==m68k_read_memory_16(RECORD+28));}
    else if(next==0x80e6e6){assert(a->mode==chase_player);}
    else if(next==0x80fbd2){assert(a->mode==amp_recover);assert((u16)a->timer==m68k_read_memory_16(RECORD+20));}
    else assert(0);
}
static void cycle(unsigned def,int group,int choice,int dx,int dy,unsigned frac,unsigned ticks){
    AvpAmp *a=setup(def,group,choice,dx,dy,frac);
    for(unsigned i=0;i<ticks&&a->mode!=chase_player;i++)step(a);
}
static void wounded(int attacking){
    AvpAmp *a=setup(1,1,0,0,0,0);
    if(attacking)for(unsigned i=0;i<14;i++)step(a);
    a->energy=99;m68k_write_memory_16(RECORD+38,99);
    for(unsigned i=0;i<6;i++)step(a);
    assert(a->mode==chase_player);
}
static void retail(int group,int choice){
    avp_april_access_mode_r878(group);avp_prototype_actor_request_r884(choice);InitAMPs();assert(avp_prototype_actor_group_r884()==0);
    AvpAmp *a=&amp_data[0];AvpAmpPlacement p={0x380,0x380,35};apply_template(a,&p);
    a->timer=4;a->angle=0;x_pos=a->xpos;y_pos=a->ypos;player_energy=1000;amp_handalien(a);
    assert(a->mode==amp_alien_clfight);for(unsigned i=0;i<7;i++)amp_alien_clfight(a);assert(player_energy==900&&a->mode==amp_handalien);
    p.def=1;apply_template(a,&p);a->timer=0;a->ldir=0;a->aux_ptr=(void*)fight_pred_knife;a->animseq=AS_FIGHT6;x_pos=a->xpos;y_pos=a->ypos;player_energy=1000;
    for(unsigned i=0;i<7;i++)amp_pred_clfight(a);assert(player_energy==950&&a->mode==amp_handpred);
}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);
    m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();avp_amp_bind_retail_source_templates_and_random();
    unsigned defs[]={0,35,37,36,1};int offsets[]={0,50*512,50*512+1,-50*512,-50*512-1,55*512,55*512+1,-55*512,-55*512-1};
    for(int group=1;group<=3;group++)for(unsigned d=0;d<5;d++){
        cycle(defs[d],group,group==1?0:2,0,0,0,1200); /* wrap entire sequence, including all 22 Alien choices */
        for(unsigned i=0;i<9;i++)for(unsigned j=0;j<9;j++)for(unsigned frac=0;frac<2;frac++)
            cycle(defs[d],group,group==1?0:2,offsets[i],offsets[j],frac?511:0,45);
    }
    wounded(0);wounded(1);
    for(int choice=0;choice<3;choice++)retail(0,choice);for(int group=1;group<=3;group++)retail(group,1);
    AvpAmp *a=setup(35,1,0,0,0,0);avp_amp_set_enemy_stat(AVP_STAT_ALIEN,AVP_STAT_DAMAGE,8);for(unsigned i=0;i<12+7;i++)a->mode(a);assert(player_energy==988);
    printf("PASS: %u original melee ticks (%u wait, %u fight, %u recovery); all Alien families and Predator sequence, boundary/fraction, wounded Predator, retail isolation, shared damage modifier\n",calls,wait_calls,fight_calls,recoil_calls);return 0;
}
