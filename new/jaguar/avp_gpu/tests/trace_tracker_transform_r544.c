/* Retail-reference diagnostic, not part of the native game. Capture ring and
 * contact commands in execution order, including commands across field edges.
 * Use only the user's verified retail cartridge; no cartridge/DRAM dumps. */
#include "jaguar/jag_machine.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

static JagMachine machine;
static uint8_t rom[4194304];
static uint64_t serial, last_field=UINT64_MAX;
static unsigned index_in_field;
static unsigned ring_count,contact_count;
static uint32_t read_ram32(const JagMachine *m,unsigned a){const uint8_t *q=m->ram+a;return (uint32_t)q[0]<<24 | (uint32_t)q[1]<<16 | (uint32_t)q[2]<<8 | q[3];}
static unsigned transforms;
static void observe_access(JagMachine *m,const JagGpuViewDramAccess *e,void *ctx){
    (void)ctx;
    if(e->master!=1u||!e->is_write||e->width!=4u||e->gpu_pc!=0xf0378cu)return;
    const uint32_t *r=m->gpu.reg[0];
    unsigned amp=r[16];
    if(amp>JAGM_RAM_SIZE-48u)return;
    if(!read_ram32(m,amp+8u))return;
    if(!(r[18]&32u))return;
    printf("transform field=%" PRIu64 " wx=%08x wy=%08x px=%08x py=%08x cos=%08x sin=%08x packed=%08x\n",m->frames,read_ram32(m,amp),read_ram32(m,amp+4u),r[6],r[7],r[9],r[10],read_ram32(m,e->address));transforms++;
}
static void observe(void *ctx,const JagBlitter *b)
{
    JagMachine *m=ctx;
    const uint32_t v[]={b->cmd,b->count,b->a1_base,b->a1_flags,b->a1_pixel,
        b->a1_fpixel,b->a1_inc,b->a1_finc,b->a1_step,b->a1_fstep,b->a1_clip,
        b->a2_base,b->a2_flags,b->a2_pixel,b->a2_step,b->iinc,
        (uint32_t)(b->patd>>32),(uint32_t)b->patd,b->zinc};
    /* Current guest HUD pointer, not the initial address: no guest bus reads. */
    const uint8_t *p=m->ram+0x2f550u;
    uint32_t hud=(uint32_t)p[0]<<24 | (uint32_t)p[1]<<16 |
        (uint32_t)p[2]<<8 | p[3];
    if(m->frames!=last_field){last_field=m->frames;index_in_field=0;}
    unsigned index=index_in_field++;
    if(b->a1_base!=hud)return;
    if(b->count==0x003c0080u && v[17]==0xededededu)ring_count++;
    if(b->count==0x00070008u && v[17]==0xececececu){
        unsigned address=m->gpu.reg[0][10];
        if(address>JAGM_RAM_SIZE-4u){fputs("bad contact coordinate address\n",stderr);exit(5);}
        const uint8_t *q=m->ram+address;
        unsigned packed=(uint32_t)q[0]<<24 | (uint32_t)q[1]<<16 | (uint32_t)q[2]<<8 | q[3];
        contact_count++;
        printf("contact field=%" PRIu64 " packed=%08x distance=%08x nearest=%08x dest=%08x cell=%u pc=%06x\n",m->frames,packed,m->gpu.reg[0][6],m->gpu.reg[0][22],b->a1_pixel,(b->a2_pixel&65535u)/8u,m->gpu.pc);
    }
    printf("field=%" PRIu64 " index=%u",(uint64_t)m->frames,index);
    for(unsigned j=0;j<sizeof v/sizeof *v;j++)printf(" %08" PRIx32,v[j]);
    puts("");serial++;
}
static int number(const char *s,unsigned long *out)
{
    char *end;errno=0;*out=strtoul(s,&end,10);
    return *s && !*end && !errno && *out<=100000ul;
}
/* Same menu input schedule as the R538/R542 captured traces. */
static uint32_t input(uint64_t field,const char *script)
{
    static const unsigned presses[]={950,1150,1400,1700,2000};
    uint32_t mask=0;
    for(unsigned i=0;i<sizeof presses/sizeof *presses;i++)
        if(field>=presses[i]&&field<presses[i]+6)mask=0x20000u;
    while(script&&*script){unsigned start,len;unsigned long mk;int used=0;
        if(sscanf(script,"%u:%u:%lx%n",&start,&len,&mk,&used)!=3||!used)break;
        if(field>=start&&field-(uint64_t)start<len)mask|=(uint32_t)mk;
        script+=used;if(*script==',')script++;else break;
    }
    return mask;
}
int main(int argc,char **argv)
{
    unsigned long start=2600,duration=600;
    if(argc<2||argc>5||(argc>2&&!number(argv[2],&start))||
       (argc>3&&(!number(argv[3],&duration)||!duration))){
        fprintf(stderr,"usage: %s AVP.jag [boot-field=2600] [capture-fields=600] [input-script]\n",argv[0]);return 2;
    }
    FILE *f=fopen(argv[1],"rb");if(!f){perror(argv[1]);return 1;}
    size_t n=fread(rom,1,sizeof rom,f);int extra=fgetc(f),failed=ferror(f);fclose(f);
    if(n!=sizeof rom||extra!=EOF||failed){fputs("expected exactly 4 MiB retail ROM\n",stderr);return 1;}
    if(jagm_init(&machine,rom,sizeof rom))return 1;
    const char *script=argc>4?argv[4]:"1250:4:4,2300:6:20000";
    while(machine.frames<start){uint64_t before=machine.frames;
        jagm_set_pad(&machine,0,input(before,script));jagm_run_frames(&machine,1);
        if(machine.frames==before){fputs("boot halted\n",stderr);return 3;}
    }
    if(!jagm_run_until_gpu_pc(&machine,0xF03000u,start,start+40)||
       jagm_read16(&machine,0x2f1dau)!=0u){fputs("Marine gameplay view not reached\n",stderr);return 3;}
    printf("view starts at field %" PRIu64 "\n",(uint64_t)machine.frames);
    printf("natural show_mt=%u, HUD=%06" PRIx32 "\n",jagm_read16(&machine,0x3106cu),jagm_read32(&machine,0x2f550u));
    /* Diagnostic tracker ownership flag only; the guest draws every pixel. */
    jagm_write16(&machine,0x3106cu,1);
    machine.on_gpu_view_dram_access=observe_access;machine.blit.on_blit=observe;machine.blit.on_blit_ctx=&machine;
    for(unsigned long k=0;k<duration;k++){
        uint64_t before=machine.frames;
        /* Pause, rotate both ways, then hold stationary for the sweep. */
        jagm_set_pad(&machine,0,k<15?0u:k<245?8u:k<475?4u:0u);
        jagm_run_frames(&machine,1);
        if(machine.frames==before){fputs("capture halted\n",stderr);return 3;}
    }
    printf("captured=%" PRIu64 " rings=%u contacts=%u\n",serial,ring_count,contact_count);
    printf("motion_transforms=%u\n",transforms);return ring_count&&transforms?0:4;
}
