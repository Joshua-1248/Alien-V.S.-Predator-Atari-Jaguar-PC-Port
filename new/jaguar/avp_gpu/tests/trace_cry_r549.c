/* R549 retail-reference diagnostic: compare the actual OP HUD CRY-domain
 * blend against the native RGB adapter on identical inputs. Aggregate counts
 * only; no cartridge/DRAM dumps. */
#include "jaguar/jag_machine.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <zlib.h>
#include <string.h>
#include "../native_cry_compositor.h"

static JagMachine machine;
static uint8_t rom[4194304];
static uint8_t qconv[131072];
static uint64_t count,roundtrip_bad,rgb_bad,word_bad,exact_bad;
static uint64_t inks[65536],bad[65536];
static unsigned maxerr;
static uint32_t rgb(uint16_t w){uint8_t r,g,b;avp_jaguar_cry16_to_rgb(w,&r,&g,&b);return (uint32_t)r<<16|(uint32_t)g<<8|b;}
void r549_observe(uint16_t dst,uint16_t src,uint16_t actual){
    uint32_t base=rgb(dst),want=rgb(actual);
    uint16_t recovered=avp_jaguar_rgb_to_cry_qconv((uint8_t)(base>>16),(uint8_t)(base>>8),(uint8_t)base,qconv,sizeof qconv);
    uint16_t adapted=src?avp_jaguar_rmw_blend_cry(recovered,src):dst;
    uint32_t host=avp_jaguar_rmw_xrgb8888(base,src,qconv,sizeof qconv);
    u32 pixel=base;u16 word=0;u8 valid=0;AvpNativeCrySurface surface={&pixel,&word,&valid,1};
    avp_native_cry_store(&surface,0,dst);avp_native_cry_rmw(&surface,0,src,qconv,sizeof qconv,0);avp_native_cry_publish(&surface);
    exact_bad+=!avp_native_cry_valid(&surface,0)||word!=actual||pixel!=want;
    count++;inks[src]++;roundtrip_bad+=recovered!=dst;word_bad+=adapted!=actual;
    if(host!=want){rgb_bad++;bad[src]++;}
    for(unsigned i=0;i<24;i+=8){unsigned a=(host>>i)&255,b=(want>>i)&255,e=a>b?a-b:b-a;if(e>maxerr)maxerr=e;}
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
    printf("hud_writes=%" PRIu64 " roundtrip_word_mismatches=%" PRIu64 " blended_word_mismatches=%" PRIu64 " rgb_mismatches=%" PRIu64 " max_channel_error=%u\n",count,roundtrip_bad,word_bad,rgb_bad,maxerr);
    for(unsigned i=0;i<65536;i++)if(inks[i])printf("ink=%04x count=%" PRIu64 " rgb_mismatch=%" PRIu64 "\n",i,inks[i],bad[i]);
    printf("native_compositor_mismatches=%" PRIu64 "\n",exact_bad);
    return count&&!exact_bad?0:4;
}
