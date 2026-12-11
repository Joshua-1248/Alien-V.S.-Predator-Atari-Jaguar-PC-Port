/* Execute the original April placement-copy loop in the existing Musashi
 * offline reference harness, then compare it to the shared PC AMP loader. */
#include "../april_actor_placement_r882.h"
#include "m68k.h"
#define BIAS 0x802000u
#define STOP 0x1000u
#define OUTPUT 0x100000u
#define COUNT 0x10000u
static unsigned char rom[0x1fe000],ram[0x200000];
#define CHECK(v) do{if(!(v)){fprintf(stderr,"FAIL %d: %s (pc=%x)\n",__LINE__,#v,m68k_get_reg(NULL,M68K_REG_PC));exit(1);}}while(0)
static unsigned read8(unsigned a){a&=0xffffffu;return a<sizeof ram?ram[a]:a>=BIAS&&a-BIAS<sizeof rom?rom[a-BIAS]:0;}
unsigned m68k_read_memory_8(unsigned a){return read8(a);}
unsigned m68k_read_memory_16(unsigned a){return read8(a)*256u+read8(a+1);}
unsigned m68k_read_memory_32(unsigned a){return (m68k_read_memory_16(a)<<16)|m68k_read_memory_16(a+2);}
void m68k_write_memory_8(unsigned a,unsigned v){CHECK(a<sizeof ram);ram[a]=(unsigned char)v;}
void m68k_write_memory_16(unsigned a,unsigned v){m68k_write_memory_8(a,v>>8);m68k_write_memory_8(a+1,v);}
void m68k_write_memory_32(unsigned a,unsigned v){m68k_write_memory_16(a,v>>16);m68k_write_memory_16(a+2,v);}
unsigned m68k_read_disassembler_16(unsigned a){return m68k_read_memory_16(a);}
unsigned m68k_read_disassembler_32(unsigned a){return m68k_read_memory_32(a);}
int jagm_int_ack(int level){(void)level;return M68K_INT_ACK_AUTOVECTOR;}
static void run(unsigned source,unsigned count){
    memset(ram+OUTPUT,0xa5,0x10000);m68k_write_memory_32(COUNT,300);
    m68k_set_reg(M68K_REG_SR,0x2700);m68k_set_reg(M68K_REG_SP,0x1ff000);m68k_write_memory_32(0x1ff000,STOP);
    m68k_set_reg(M68K_REG_A2,OUTPUT);m68k_set_reg(M68K_REG_A3,source);m68k_set_reg(M68K_REG_A6,COUNT);m68k_set_reg(M68K_REG_D6,11);m68k_set_reg(M68K_REG_PC,BIAS+0xc566);
    unsigned i;for(i=0;i<200000&&m68k_get_reg(NULL,M68K_REG_PC)!=STOP;i++){unsigned pc=m68k_get_reg(NULL,M68K_REG_PC);CHECK(pc>=BIAS+0xc566&&pc<=BIAS+0xc5ce);m68k_execute(1);}CHECK(i<200000);CHECK(m68k_get_reg(NULL,M68K_REG_A2)==OUTPUT+48*count);CHECK(m68k_read_memory_32(COUNT)==300-count);CHECK(ram[OUTPUT+48*count]==0xa5);
}
int main(int argc,char **argv){CHECK(argc==3);FILE *f=fopen(argv[1],"rb");CHECK(f);CHECK(fread(rom,1,sizeof rom,f)==sizeof rom&&fgetc(f)==EOF);fclose(f);m68k_init();m68k_set_cpu_type(M68K_CPU_TYPE_68000);m68k_pulse_reset();
    AvpProtoLevelR873 *p=malloc(sizeof *p);CHECK(p);unsigned total=0,accepted=0,outside=0,variant=0,fractional=0,health=0;
    for(unsigned level=1;level<=12;level++){CHECK(avp_proto_load_april_r873(argv[2],level,p));for(unsigned group=0;group<3;group++){
        unsigned n=p->actor_count[group],src=m68k_read_memory_32(BIAS+0x1e90+(group==0?0u:group==1?2u:1u)*48+4*(level-1));CHECK(src>=BIAS&&src-BIAS+6*n+2<=sizeof rom);CHECK(!memcmp(rom+src-BIAS,p->actors[group],6*n));CHECK(m68k_read_memory_16(src+6*n)==0xffffu);run(src,n);
        for(unsigned j=0;j<n;j++){const unsigned char *r=p->actors[group]+6*j;unsigned x=avp_proto_be16_r873(r),y=avp_proto_be16_r873(r+2),d=avp_proto_be16_r873(r+4),o=OUTPUT+48*j;CHECK(m68k_read_memory_32(o)==x*256u);CHECK(m68k_read_memory_32(o+4)==y*256u);unsigned def=m68k_read_memory_32(BIAS+0x35deu+4*d);CHECK(m68k_read_memory_32(o+8)==m68k_read_memory_32(def));CHECK(m68k_read_memory_16(o+12)==m68k_read_memory_16(def+4));
            CHECK(m68k_read_memory_16(o+0x26)==100u&&m68k_read_memory_16(o+0x28)==100u);health++;
            AvpAmpPlacement q;int ok=avp_april_actor_placement_r882(r,&q);total++;if(!ok){CHECK(x>=0x4000u||y>=0x4000u);outside++;continue;}
            CHECK((unsigned)(u16)q.x==x&&(unsigned)(u16)q.y==y&&q.def==d);accepted++;if((d==0||d==2||d==35)&&((x&255)!=128||(y&255)!=128))fractional++;
            if(d==35){CHECK(level==3&&group==0&&m68k_read_memory_16(o+12)==AC_ALIEN&&m68k_read_memory_32(o+30)==1u);variant++;}
        }
    }}free(p);CHECK(health==927);CHECK(total==927&&accepted==920&&outside==7&&variant==1);printf("PASS: 36 original list initializations, %u source records, %u importable, %u out-of-map excluded, %u bite variant, %u fractional Alien/Marine starts\n",total,accepted,outside,variant,fractional);printf("PASS: %u original initialized energy/oldenergy pairs = 100/100\n",health);return 0;
}
