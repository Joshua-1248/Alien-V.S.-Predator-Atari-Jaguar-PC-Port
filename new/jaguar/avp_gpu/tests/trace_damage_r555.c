/* R555: inspect scene modifier descriptor and compare reference OP
 * writes to independent arithmetic. Inject selected inks at OP input only. */
#include "jaguar/jag_machine.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <zlib.h>
#include <string.h>
#include "jaguar/cry.h"

static JagMachine machine;
static uint8_t rom[4194304];
static uint8_t qconv[131072];
static uint64_t natural,controlled,bad;
static int sat(int x,int hi){return x<0?0:x>hi?hi:x;}
static int sx(unsigned x,unsigned half){return x>=half?(int)x-(int)(2*half):(int)x;}
void r555_observe(uint64_t field,uint16_t dst,uint16_t ink,uint16_t actual,int injected){
    (void)field;
    uint16_t want=(uint16_t)((sat((dst>>12)+sx(ink>>12,8),15)<<12)|(sat(((dst>>8)&15)+sx((ink>>8)&15,8),15)<<8)|sat((dst&255)+sx(ink&255,128),255));
    if(injected)controlled++;else natural++;
    bad+=want!=actual;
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
    if(memcmp(rom+0x3fa650,"GZIP",4))return 1;
    z_stream z={0};z.next_in=rom+0x3fa658;z.avail_in=(unsigned)rom[0x3fa654]<<24|(unsigned)rom[0x3fa655]<<16|(unsigned)rom[0x3fa656]<<8|rom[0x3fa657];z.next_out=qconv;z.avail_out=sizeof qconv;
    if(inflateInit2(&z,31)!=Z_OK)return 1;
    if(inflate(&z,Z_FINISH)!=Z_STREAM_END||z.total_out!=sizeof qconv)return 1;
    inflateEnd(&z);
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

    for(unsigned long k=0;k<duration;k++){
        uint64_t before=machine.frames;
        /* Pause, rotate both ways, then hold stationary for the sweep. */
        jagm_set_pad(&machine,0,k<15?0u:k<245?8u:k<475?4u:0u);
        jagm_run_frames(&machine,1);
        if(machine.frames==before){fputs("capture halted\n",stderr);return 3;}
    }
    printf("natural_writes=%" PRIu64 " controlled_writes=%" PRIu64 " mismatches=%" PRIu64 "\n",natural,controlled,bad);
    return natural&&controlled&&!bad?0:4;
}
