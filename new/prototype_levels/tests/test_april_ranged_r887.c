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
/* Set up the original free stack and 64x64 empty collision map. */
static unsigned launches,flight;
static int blocked;
static int safe(void *u,s32 x,s32 y,s16 h,u16 w){(void)u;(void)x;(void)y;assert(w==20&&(h==20||h==80));return blocked?1:AVP_COLL_SAFE;}
static void rom_init(void){
    memset(ram,0,sizeof ram);m68k_write_memory_16(0x47d6,1);m68k_write_memory_32(0x27330,0x180004);
    for(unsigned i=0;i<4;i++)m68k_write_memory_8(0x180003-i,i+1);
    m68k_write_memory_32(0x26b7c,RECORD);m68k_write_memory_16(0x28384,1);m68k_write_memory_16(0x9fdd6,64);
}
static void compare_launch(unsigned kind,int dx,int dy){
    avp_april_access_mode_r878(1);avp_prototype_actor_request_r884(0);InitAMPs();reset_free_list();
    AvpAmp *a=amp_req();*a=(AvpAmp){0};a->xpos=0x108123;a->ypos=0x108321;a->energy=a->oldenergy=100;
    a->creature=kind==AC_FIRE?AC_HUMAN:AC_PREDATOR;
    a->mode=kind==AC_FIRE?amp_launchfire:kind==AC_SMART?amp_disc_prepare:amp_laser;
    x_pos=(u32)(a->xpos+dx);y_pos=(u32)(a->ypos+dy);
    rom_init();m68k_write_memory_32(RECORD,a->xpos);m68k_write_memory_32(RECORD+4,a->ypos);
    m68k_write_memory_32(0x2737a,x_pos);m68k_write_memory_32(0x2737e,y_pos);
    unsigned entry=kind==AC_FIRE?0x80f6a6:kind==AC_SMART?0x80f524:0x80f93c;
    unsigned count=kind==AC_FIRE?4:1,ticks=kind==AC_FIRE?2:4,oldfree=free_count;
    for(unsigned i=0;i<ticks;i++){invoke(entry);a->mode(a);assert(free_count==oldfree-(i+1==ticks?count:0));assert(a->animframe==m68k_read_memory_16(RECORD+16));}
    for(unsigned i=0;i<count;i++){
        unsigned r=RECORD+48*(i+1);AvpAmp *p=NULL;
        for(unsigned j=0;j<host_amp_capacity;j++)if(amp_data[j].mode&&amp_data[j].creature==kind&&amp_data[j].timer==(s32)m68k_read_memory_16(r+20)){p=&amp_data[j];break;}
        assert(p);if(((u32)p->xpos&0xffffffu)!=(m68k_read_memory_32(r)&0xffffffu))fprintf(stderr,"kind=%u dx=%d dy=%d host x=%x y=%x vx=%x vy=%x rom x=%x y=%x vx=%x vy=%x\n",kind,dx,dy,(u32)p->xpos,(u32)p->ypos,(u32)p->xvector,(u32)p->yvector,m68k_read_memory_32(r),m68k_read_memory_32(r+4),m68k_read_memory_32(r+30),m68k_read_memory_32(r+34));assert(((u32)p->xpos&0xffffffu)==(m68k_read_memory_32(r)&0xffffffu));assert(((u32)p->ypos&0xffffffu)==(m68k_read_memory_32(r+4)&0xffffffu));
        assert(((u32)p->xvector&0xffffffu)==(m68k_read_memory_32(r+30)&0xffffffu));assert(((u32)p->yvector&0xffffffu)==(m68k_read_memory_32(r+34)&0xffffffu));assert((u16)p->yoffset==m68k_read_memory_16(r+44));launches++;
    }
    if(kind!=AC_BOLT){unsigned end=kind==AC_FIRE?0x80f9fc:entry;for(unsigned j=0;j<2;j++){invoke(end);a->mode(a);assert(a->animframe==m68k_read_memory_16(RECORD+16));}assert(a->mode==chase_player&&m68k_read_memory_32(RECORD+8)==0x80e6e6);}
}
static void compare_flight(unsigned kind,unsigned delay,int dx,int dy,int hit){
    avp_april_access_mode_r878(1);avp_prototype_actor_request_r884(0);InitAMPs();reset_free_list();
    AvpAmp *p=amp_req();*p=(AvpAmp){0};p->creature=kind;p->animseq=AS_STAND;p->timer=(s32)delay;p->xpos=hit==3?0x100123:0x108123;p->ypos=0x108321;p->xvector=dx;p->yvector=dy;p->mode=kind==AC_SMART?discmove:flame_on;
    rom_init();m68k_write_memory_32(RECORD,p->xpos);m68k_write_memory_32(RECORD+4,p->ypos);m68k_write_memory_32(RECORD+30,dx);m68k_write_memory_32(RECORD+34,dy);m68k_write_memory_16(RECORD+20,delay);m68k_write_memory_16(RECORD+14,1);m68k_write_memory_32(RECORD+8,kind==AC_SMART?0x80f5ea:0x80f85a);
    unsigned px=((u32)p->xpos+(u32)dx)&0xfffe00u,py=((u32)p->ypos+(u32)dy)&0xfffe00u;
    AvpAmp *victim=NULL;
    if(hit==2){victim=amp_req();*victim=(AvpAmp){0};victim->xpos=(s32)px;victim->ypos=(s32)py;victim->energy=100;victim->mode=chase_player;collmap[(py>>16)*AVP_AMP_GRID_W+(px>>16)]=(u16)amp_number(victim);m68k_write_memory_8(0x27382+(py>>16)*64+(px>>16),2);m68k_write_memory_32(RECORD+48,px);m68k_write_memory_32(RECORD+52,py);m68k_write_memory_16(RECORD+48+38,100);m68k_write_memory_16(RECORD+24,1);}
    if(hit==3){blocked=1;m68k_write_memory_8(0x2c000+8*((py>>16)*64+(px>>16)),8);}
    x_pos=hit==1?(((u32)p->xpos+(u32)dx)&0xfffe00u):0x308000;y_pos=hit==1?(((u32)p->ypos+(u32)dy)&0xfffe00u):0x308000;player_energy=1000;
    m68k_write_memory_32(0x2737a,x_pos);m68k_write_memory_32(0x2737e,y_pos);m68k_write_memory_16(0x27360,1000);
    for(unsigned i=0;i<12&&p->mode;i++){
        invoke(kind==AC_SMART?0x80f5ea:0x80f85a);p->mode(p);flight++;
        assert((u16)player_energy==m68k_read_memory_16(0x27360));assert(!!p->mode==!!m68k_read_memory_32(RECORD+8));
        if(p->mode){assert(p->animframe==m68k_read_memory_16(RECORD+16));assert((u32)p->xpos==m68k_read_memory_32(RECORD));assert((u32)p->ypos==m68k_read_memory_32(RECORD+4));assert(p->animseq==m68k_read_memory_16(RECORD+14));}
    }
    if(hit==1)assert(player_energy==980&&!p->mode);
    if(hit==2)assert(victim->energy==90&&m68k_read_memory_16(RECORD+48+38)==90&&!p->mode&&player_energy==1000);
    if(hit==3)assert(!p->mode&&player_energy==1000);
    blocked=0;
}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);
    m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();avp_amp_bind_retail_source_templates_and_random();
    AvpRuntimeOps ops={0};ops.safe_pos=safe;avp_runtime_bind(&ops);
    unsigned kinds[]={AC_SMART,AC_BOLT,AC_FIRE};int d[]={-0x20000,-0x8000,0,0x8000,0x20000};
    for(unsigned k=0;k<3;k++)for(unsigned x=0;x<5;x++)for(unsigned y=0;y<5;y++)compare_launch(kinds[k],d[x],d[y]);
    for(unsigned k=0;k<3;k++)for(unsigned delay=1;delay<=(k==0?1u:4u);delay++)for(int dx=-1;dx<=1;dx++)for(int dy=-1;dy<=1;dy++)if(dx||dy)for(int hit=0;hit<=1;hit++)compare_flight(kinds[k],delay,dx*10240,dy*6144,hit);
    for(unsigned k=0;k<3;k++){compare_flight(kinds[k],1,10240,6144,2);compare_flight(kinds[k],1,512,0,3);}
    for(int group=0;group<4;group++)for(int choice=0;choice<3;choice++){avp_april_access_mode_r878(group);avp_prototype_actor_request_r884(choice);InitAMPs();AvpAmp p={0};assert(april_npc_projectile_r887(&p)==(group!=0&&(choice==2||(group==1&&choice==0))));p.flags=1u<<AMP_PLAYER;assert(!april_npc_projectile_r887(&p));}
    printf("PASS: %u original launch/flight calls, %u projectile records, %u flight ticks\n",calls,launches,flight);return 0;
}
