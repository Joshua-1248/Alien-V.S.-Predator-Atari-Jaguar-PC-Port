/* Original April 68000 egg/Facehugger mode versus the actual projected AMP handlers.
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
static unsigned eggs,attachments;
static void init(int group,int choice){
    avp_april_access_mode_r878(group);avp_prototype_actor_request_r884(choice);InitAMPs();reset_free_list();
    memset(ram,0,sizeof ram);m68k_write_memory_16(0x47d6,1);m68k_write_memory_32(0x27330,0x180004);m68k_write_memory_16(0x28384,1);
    score=100;hugkill=0;player_energy=1000;
}
static AvpAmp *spawn(unsigned def){
    AvpAmp *a=amp_req();*a=(AvpAmp){0};AvpAmpPlacement p={0x1081,0x1083,(u16)def};apply_template(a,&p);a->xpos=0x108123;a->ypos=0x108321;
    m68k_write_memory_32(RECORD,a->xpos);m68k_write_memory_32(RECORD+4,a->ypos);m68k_write_memory_16(RECORD+12,a->creature);m68k_write_memory_16(RECORD+38,a->energy);m68k_write_memory_16(RECORD+40,a->oldenergy);m68k_write_memory_16(RECORD+42,1);m68k_write_memory_32(0x5c5e,score);return a;
}
static void egg(int group,int choice,int species,int dx,int dy,unsigned frame,int hp){
    init(group,choice);player_type=species;AvpAmp *a=spawn(3);assert(a->mode==eggwait);a->animframe=(u16)frame;a->energy=(s16)hp;
    m68k_write_memory_32(RECORD+8,0x80ffa0);m68k_write_memory_16(RECORD+16,frame);m68k_write_memory_16(RECORD+38,(u16)hp);
    x_pos=0x108000+dx;y_pos=0x108200+dy;m68k_write_memory_32(0x2737a,x_pos);m68k_write_memory_32(0x2737e,y_pos);
    unsigned before=free_count;
    for(unsigned i=0;i<10&&a->mode;i++){
        invoke(0x80ffa0);a->mode(a);++eggs;
        assert(a->animframe==m68k_read_memory_16(RECORD+16));assert((u16)a->energy==m68k_read_memory_16(RECORD+38));assert((u32)score==m68k_read_memory_32(0x5c5e));assert(free_count==before);
        unsigned next=m68k_read_memory_32(RECORD+8);
        if(next==0x80fd18){assert(!a->mode&&a->host_static&&!(a->flags&(1u<<AMP_KILLABLE)));assert(!m68k_read_memory_16(RECORD+42));assert(!collmap[16*AVP_AMP_GRID_W+16]);}
        else{assert(next==0x80ffa0&&a->mode==eggwait);assert(collmap[16*AVP_AMP_GRID_W+16]==amp_number(a));}
        if(i==4){x_pos=0x408000;y_pos=0x408000;m68k_write_memory_32(0x2737a,x_pos);m68k_write_memory_32(0x2737e,y_pos);}
    }
}
static void attach(int group,int choice){
    init(group,choice);player_type=PT_HUMAN;AvpAmp *a=spawn(4);assert(a->mode==chase_player);a->mode=amp_closehug;a->animframe=0;a->animseq=AS_FIGHT1;
    m68k_write_memory_32(RECORD+8,0x80f4ee);unsigned before=free_count;
    for(unsigned i=0;i<4;i++){invoke(0x80f4ee);a->mode(a);attachments++;assert(a->animframe==m68k_read_memory_16(RECORD+16));assert((u16)hugkill==m68k_read_memory_16(0x28386));assert(!!a->mode==!!m68k_read_memory_32(RECORD+8));}
    assert(free_count==before+1&&m68k_read_memory_32(0x27330)==0x180005&&player_energy==1000);
}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();avp_amp_bind_retail_source_templates_and_random();
    int offsets[]={0,65536,65537,-65536,-65537};int health[]={100,99,1,0,-1};int species[]={PT_HUMAN,PT_ALIEN,PT_PREDATOR};
    for(unsigned sp=0;sp<3;sp++)for(unsigned x=0;x<5;x++)for(unsigned y=0;y<5;y++)for(unsigned frame=0;frame<5;frame++)for(unsigned h=0;h<5;h++)egg(1,0,species[sp],offsets[x],offsets[y],frame,health[h]);
    for(int g=1;g<4;g++){egg(g,2,PT_HUMAN,0,0,0,100);attach(g,2);}
    init(1,0);player_type=PT_HUMAN;AvpAmp *a=spawn(3);x_pos=y_pos=0x408000;unsigned free_before=free_count;assert(avp_amp_dev_activate_eggs()==1);for(int i=0;i<25;i++)a->mode(a);assert(a->animframe==4&&a->mode==eggwait&&free_before==free_count);assert(avp_amp_dev_activate_eggs()==0);a->energy=0;a->mode(a);assert(score==130);
    for(int g=0;g<4;g++){init(g,1);player_type=PT_ALIEN;a=spawn(3);a->mode(a);assert(a->animframe==0&&a->mode==eggwait);assert(avp_amp_dev_activate_eggs()==1&&a->mode==egg_open_mode);AvpAmp *h=spawn(4);assert(h->mode==amp_start_hug_mode);}
    printf("PASS: %u original egg ticks, %u attachment ticks; activation cheat, retail isolation, all player species, death and score\n",eggs,attachments);return 0;
}
