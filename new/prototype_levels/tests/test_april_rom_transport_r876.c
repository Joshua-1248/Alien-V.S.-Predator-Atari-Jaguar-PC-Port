/* Offline original 68000 routine parity. Compile against the existing Musashi
 * library, not a new game loop. ROM is supplied privately by the user. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "m68k.h"
#include "../prototype_transport_r876.h"
#include "../prototype_access_r878.h"
#define BIAS 0x802000u
#define MAZE 0x2c000u
#define STOP 0x1000u
static uint8_t rom[0x1fe000],ram[0x200000];
static unsigned calls;
static uint8_t read8(unsigned a){a&=0xffffffu;return a<sizeof ram?ram[a]:a>=BIAS&&a-BIAS<sizeof rom?rom[a-BIAS]:0;}
unsigned m68k_read_memory_8(unsigned a){return read8(a);}
unsigned m68k_read_memory_16(unsigned a){return read8(a)*256u+read8(a+1);}
unsigned m68k_read_memory_32(unsigned a){return (m68k_read_memory_16(a)<<16)|m68k_read_memory_16(a+2);}
void m68k_write_memory_8(unsigned a,unsigned v){a&=0xffffffu;if(a>=sizeof ram){fprintf(stderr,"Unexpected write %x\n",a);exit(2);}ram[a]=(uint8_t)v;}
void m68k_write_memory_16(unsigned a,unsigned v){m68k_write_memory_8(a,v>>8);m68k_write_memory_8(a+1,v);}
void m68k_write_memory_32(unsigned a,unsigned v){m68k_write_memory_16(a,v>>16);m68k_write_memory_16(a+2,v);}
unsigned m68k_read_disassembler_16(unsigned a){return m68k_read_memory_16(a);}
unsigned m68k_read_disassembler_32(unsigned a){return m68k_read_memory_32(a);}
int jagm_int_ack(int level){(void)level;return M68K_INT_ACK_AUTOVECTOR;}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s (PC=%x)\n",__LINE__,#x,m68k_get_reg(NULL,M68K_REG_PC));exit(1);}}while(0)
static void w16(unsigned a,unsigned v){m68k_write_memory_16(a,v);}
static void w32(unsigned a,unsigned v){m68k_write_memory_32(a,v);}
static unsigned r16(unsigned a){return m68k_read_memory_16(a);}
static void reg(m68k_register_t r,unsigned v){m68k_set_reg(r,v);}
static void invoke(unsigned off){
    reg(M68K_REG_SR,0x2700);reg(M68K_REG_SP,0x1ff000);w32(0x1ff000,STOP);reg(M68K_REG_PC,BIAS+off);
    for(unsigned i=0;i<4096;i++){
        unsigned pc=m68k_get_reg(NULL,M68K_REG_PC);
        if(pc==STOP){calls++;return;}
        /* Failure sound is outside the tested CPU routine. Preserve stack
         * return semantics, omit audio hardware effect only. */
        if(pc==0x80825cu){unsigned sp=m68k_get_reg(NULL,M68K_REG_SP);reg(M68K_REG_PC,m68k_read_memory_32(sp));reg(M68K_REG_SP,sp+4);continue;}
        CHECK(pc>=BIAS&&pc-BIAS<sizeof rom);m68k_execute(1);
    }
    CHECK(0);
}
static void clear_exit(void){w16(0x47d8,0);w16(0x47da,0xffff);w16(0x47dc,0xffff);}
static void check_exit(unsigned p){CHECK(r16(0x47da)==r16(p+2));CHECK(r16(0x47dc)==r16(p+4));CHECK(r16(0x47d8)==r16(p+6));}
static unsigned exit_record(unsigned level,unsigned marker){unsigned p=m68k_read_memory_32(BIAS+0x14c0+(level-1)*4);while(r16(p)){if(r16(p)==marker)return p;p+=8;}return 0;}
static void load_map(const char *root,unsigned level){char path[4096];snprintf(path,sizeof path,"%s/1994-04-08/levels/level_%02u/maze_64x64_8byte_cells.bin",root,level);FILE *f=fopen(path,"rb");CHECK(f);CHECK(fseek(f,8,SEEK_SET)==0);CHECK(fread(ram+MAZE,1,32768,f)==32768);fclose(f);}
int main(int argc,char **argv){CHECK(argc==3);FILE *f=fopen(argv[1],"rb");CHECK(f);CHECK(fread(rom,1,sizeof rom,f)==sizeof rom);CHECK(fgetc(f)==EOF);fclose(f);m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();
    unsigned exits=0,lift_checks=0,airlocks=0,access=0,arrival=0,full_access=0,key_cases=0;
    ram[0x5c98]=7;ram[0x5c99]=9;invoke(0x94c4);CHECK(!ram[0x5c98]&&!ram[0x5c99]);
    avp_april_access_mode_r878(1);avp_april_access_reset_r878();
    CHECK(avp_april_access_get_r878().lower==0&&avp_april_access_get_r878().upper==0);
    for(unsigned lo=0;lo<=10;lo++)for(unsigned up=0;up<=10;up++)for(unsigned keys=0;keys<16;keys++){
        ram[0x5c98]=(uint8_t)lo;ram[0x5c99]=(uint8_t)up;
        unsigned pad=0x7fffffffu;
        static const unsigned bits[]={2,1,6,5};
        for(unsigned k=0;k<4;k++)if(keys&(1u<<k))pad&=~(1u<<bits[k]);
        w32(0x4570,pad);invoke(0x8fec);
        CHECK(avp_april_access_set_r878((AvpAprilAccessR878){(uint8_t)lo,(uint8_t)up}));
        avp_april_access_adjust_r878((int)!!(keys&1)-(int)!!(keys&2),(int)!!(keys&4)-(int)!!(keys&8));
        AvpAprilAccessR878 state=avp_april_access_get_r878();
        CHECK(state.lower==ram[0x5c98]&&state.upper==ram[0x5c99]);key_cases++;
    }
    w16(0x47c2,6);w16(0x47c4,7);w16(0x47c6,14);w16(0x47c8,519);
    for(unsigned lv=1;lv<=12;lv++){
        load_map(argv[2],lv);w16(0x47d6,lv);
        unsigned p=m68k_read_memory_32(BIAS+0x14c0+(lv-1)*4);
        for(;r16(p);p+=8){clear_exit();reg(M68K_REG_A4,MAZE+r16(p));invoke(0x93a2);check_exit(p);exits++;
            /* Original arrival function preserves fractional X/Y and heading. */
            w32(0x4646,0x00123456);w32(0x464a,0x00345678);w32(0x464e,0xabcdef01);invoke(0x8714);
            CHECK(m68k_read_memory_32(0x4646)==((r16(p+2)<<16)|0x3456u));CHECK(m68k_read_memory_32(0x464a)==((r16(p+4)<<16)|0x5678u));CHECK(m68k_read_memory_32(0x464e)==0xabcdef01u);arrival++;
        }
        /* Every heading in every cell that contains a marker; test with both
         * native door states. Verify first-marker priority, blocked/no-route
         * behavior and actual integer destination. */
        for(unsigned c=0;c<4096;c++){
            uint8_t *m=ram+MAZE;unsigned islift=0;for(unsigned s=0;s<4;s++)islift|=m[8*c+s]==0x40u;if(!islift)continue;
            for(unsigned side=0;side<4;side++){
                unsigned a=side^1u;if(m[c*8+a]!=0x40)a^=2u;
                unsigned doff=avp_april_door_offset_r876(c,a);if(doff>=32768u)continue;
                unsigned orig=m[doff];
                for(unsigned blocked=0;blocked<2;blocked++){
                    m[doff]=blocked?4u:0u;
                    unsigned marker=0,rec=0;if(avp_april_lift_marker_r876(m,32768,c,side,&marker))rec=exit_record(lv,marker);
                    clear_exit();reg(M68K_REG_A0,MAZE+c*8);reg(M68K_REG_D4,side);invoke(0x935c);
                    if(rec)check_exit(rec);else CHECK(r16(0x47d8)==0&&r16(0x47da)==0xffff);lift_checks++;
                }m[doff]=(uint8_t)orig;
            }
        }
        /* Verify both native permission classes: odd codes -> second counter,
         * even codes -> first counter. Deny below threshold, allow at threshold. */
        invoke(0x94f2);p=m68k_read_memory_32(0x5ca6);
        if(p)for(;r16(p);p+=4){unsigned code=r16(p+2);if(!code||code>=0x8000u)continue;
            unsigned need=(code+1u)/2u;
            for(unsigned lo=0;lo<=10;lo++)for(unsigned up=0;up<=10;up++){
                ram[0x5c98]=(uint8_t)lo;ram[0x5c99]=(uint8_t)up;
                reg(M68K_REG_A0,MAZE+r16(p));invoke(0x942e);
                int native=(m68k_get_reg(NULL,M68K_REG_D0)&255u)==0u;
                CHECK(native==avp_april_access_allows_r878((AvpAprilAccessR878){(uint8_t)lo,(uint8_t)up},code));full_access++;
            }
            for(unsigned allowed=0;allowed<2;allowed++){
                ram[0x5c98]=ram[0x5c99]=10;ram[(code&1)?0x5c99:0x5c98]=(uint8_t)(allowed?need:need-1u);
                reg(M68K_REG_A0,MAZE+r16(p));invoke(0x942e);CHECK((m68k_get_reg(NULL,M68K_REG_D0)&255u)==(allowed?0u:255u));access++;
            }
        }
    }
    for(unsigned i=0;i<sizeof avp_april_interlocks_r876/sizeof avp_april_interlocks_r876[0];i++){
        const AvpAprilInterlockR876 *a=avp_april_interlocks_r876+i;load_map(argv[2],a->level);w16(0x47d6,a->level);
        unsigned p=m68k_read_memory_32(BIAS+0x1450+4*(a->level-1));CHECK(p);while(r16(p)&&r16(p)!=a->door)p+=6;CHECK(r16(p)==a->door);
        unsigned list=m68k_read_memory_32(p+2);for(unsigned j=0;j<a->count;j++)CHECK(r16(list+2*j)==a->required[j]);CHECK(r16(list+2*a->count)==0);
        /* Find native exit at canonical state owner. */
        unsigned rec=m68k_read_memory_32(BIAS+0x14c0+4*(a->level-1));while(r16(rec)&&avp_april_door_offset_r876(r16(rec)/8,r16(rec)%8)!=a->door)rec+=8;CHECK(r16(rec));
        for(unsigned blocked=0;blocked<=a->count;blocked++){
            for(unsigned j=0;j<a->count;j++)ram[MAZE+a->required[j]]=blocked==j+1?4u:0u;
            clear_exit();reg(M68K_REG_D7,a->door);reg(M68K_REG_A4,MAZE+r16(rec));invoke(0x93e2);if(!blocked)check_exit(rec);else CHECK(!r16(0x47d8));airlocks++;
        }
    }
    CHECK(exits==103&&arrival==103&&access==270&&airlocks==13&&full_access==16335&&key_cases==1936);
    printf("R878: %u exact native two-counter decisions and %u keypad state transitions PASS\n",full_access,key_cases);
    printf("Original April 68000 parity: %u exits, %u arrivals, %u lift selection/state cases, %u numeric access decisions, %u airlock cases; %u native routine calls PASS\n",exits,arrival,lift_checks,access,airlocks,calls);return 0;
}
