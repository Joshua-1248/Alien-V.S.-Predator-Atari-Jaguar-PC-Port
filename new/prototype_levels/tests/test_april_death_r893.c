/* Original April 68000 death mode versus the actual projected AMP handlers.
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

static void init(int group,int choice){
    avp_april_access_mode_r878(group);avp_prototype_actor_request_r884(choice);InitAMPs();reset_free_list();
    memset(ram,0,sizeof ram);m68k_write_memory_16(0x28384,1);score=123;player_energy=1000;
}
static AvpAmp *spawn(unsigned def){
    AvpAmp *a=amp_req();*a=(AvpAmp){0};AvpAmpPlacement p={0x1081,0x1083,(u16)def};apply_template(a,&p);return a;
}
static void death(unsigned def,int group,int species,unsigned old_alt,unsigned flags,int hp,u32 initial){
    init(group,2);player_type=species;AvpAmp *a=spawn(def);a->energy=(s16)hp;a->animframe=2;
    a->flags|=(u16)(flags|(old_alt?(1u<<AMP_ALTFRAME):0));score=(s32)initial;
    x_pos=a->xpos;y_pos=a->ypos;
    m68k_write_memory_32(RECORD,a->xpos);m68k_write_memory_32(RECORD+4,a->ypos);
    m68k_write_memory_32(RECORD+8,0x80e6e6);m68k_write_memory_16(RECORD+12,a->creature);
    m68k_write_memory_16(RECORD+14,a->animseq);m68k_write_memory_16(RECORD+16,a->animframe);
    m68k_write_memory_16(RECORD+38,(u16)hp);m68k_write_memory_16(RECORD+40,a->oldenergy);
    m68k_write_memory_16(RECORD+42,1|(old_alt?0x8000:0));m68k_write_memory_32(0x5c5e,initial);
    invoke(0x80e6e6);chase_player(a);
    for(unsigned i=0;;i++){
        assert(i<60);assert(a->animframe==m68k_read_memory_16(RECORD+16));
        assert(a->animseq==m68k_read_memory_16(RECORD+14));
        assert(a->energy==0&&m68k_read_memory_16(RECORD+38)==0);
        assert((u32)score==m68k_read_memory_32(0x5c5e));
        assert(!!(a->flags&(1u<<AMP_ALTFRAME))==!!(m68k_read_memory_16(RECORD+42)&0x8000));
        assert(player_energy==1000&&!(a->flags&(1u<<AMP_KILLABLE)));
        unsigned next=m68k_read_memory_32(RECORD+8);
        if(next==0x80fd18){assert(!a->mode&&a->host_static);break;}
        assert(next==0x80fb12&&a->mode==amp_pred_dead);
        u32 prev=(u32)score;int due=avp_mp_amp_native_death_score_due(a);
        invoke(next);a->mode(a);assert(due==((u32)score!=prev));
    }
    assert(!collmap[16*AVP_AMP_GRID_W+16]);
    assert((def==0||def==5)==(a->animseq==AS_HIDDEN));
}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();avp_amp_bind_retail_source_templates_and_random();
    unsigned defs[]={0,1,2,4,5};int species[]={PT_HUMAN,PT_ALIEN,PT_PREDATOR};u32 scores[]={0,123,0x7fffffffu,0xfffffff0u};unsigned flagcases[]={0,1u<<AMP_PHIT,(1u<<AMP_PHIT)|(1u<<AMP_INVHIT),(1u<<AMP_PHIT)|(1u<<AMP_CLOSEHIT)};
    unsigned cases=0;
    for(int g=1;g<=3;g++)for(unsigned d=0;d<5;d++)for(unsigned p=0;p<3;p++)for(unsigned alt=0;alt<2;alt++)for(unsigned fl=0;fl<4;fl++)for(unsigned sc=0;sc<4;sc++){death(defs[d],g,species[p],alt,flagcases[fl],-1,scores[sc]);cases++;}
    for(unsigned d=0;d<5;d++){init(1,2);AvpAmp *a=spawn(defs[d]);assert(avp_amp_dev_kill_enemies(-1)==1);for(unsigned i=0;i<60&&a->mode;i++)a->mode(a);assert(score==123&&!a->mode);}
    for(int g=0;g<=3;g++){init(g,1);player_type=PT_HUMAN;AvpAmp *a=spawn(0);a->flags|=1u<<AMP_PHIT;a->energy=0;x_pos=y_pos=0;chase_player(a);for(unsigned i=0;i<60&&a->mode!=amp_acid;i++)a->mode(a);assert(a->mode==amp_acid&&score==10123);}
    printf("PASS: %u original death routine calls across %u cases; actor bank isolation, alternate-frame cadence, 32-bit score wrap, multiplayer score-due boundary, cheat kills, retail acid and scoring\n",calls,cases);return 0;
}
