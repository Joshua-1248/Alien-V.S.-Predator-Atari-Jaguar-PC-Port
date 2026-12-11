/* PC-only, opt-in diagnostic recorder. Single host/event thread. */
#ifndef AVP_PC_DIAGNOSTICS_R840_H
#define AVP_PC_DIAGNOSTICS_R840_H
#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <stdlib.h>
enum { DIAG_RENDER=1u, DIAG_TIMING=2u, DIAG_ART=4u, DIAG_HUD=8u,
       DIAG_MODAL=16u, DIAG_GAME=32u, DIAG_AUDIO=64u, DIAG_GENERAL=128u,
       DIAG_ALL=255u, DIAG_COUNT=8 };
static const char *const avp_diag_names_r840[DIAG_COUNT]={
    "Renderer / fallbacks", "Frame pacing / timings", "World / texture transfers",
    "HUD / automap / vision", "Pause / fades / terminals", "Gameplay / input",
    "Audio configuration / events", "General / shutdown"};
typedef struct AvpDiagR840 {
    FILE *file; unsigned mask; int failed;
    uint64_t start_ns, last_frame_ns, window_ns, sum_ns, max_ns;
    unsigned samples, over16, over33, over50;
    uint64_t hud_ns[5], hud_max_ns[5]; unsigned hud_samples[5];
    char path[1024];
} AvpDiagR840;
static inline int avp_diag_contains_r840(const char *s,const char *needle){
    for(;*s;s++){size_t i=0;while(needle[i]&&s[i]&&tolower((unsigned char)s[i])==tolower((unsigned char)needle[i]))i++;if(!needle[i])return 1;}return 0;
}
static inline unsigned avp_diag_category_r840(const char *s){
    if(avp_diag_contains_r840(s,"slow submit")||avp_diag_contains_r840(s,"slow rejected")||avp_diag_contains_r840(s,"timing")||avp_diag_contains_r840(s,"spikes")||avp_diag_contains_r840(s,"benchmark")||avp_diag_contains_r840(s,"waits")||avp_diag_contains_r840(s,"CPU stages"))return DIAG_TIMING;
    if(avp_diag_contains_r840(s,"HUD gate")||avp_diag_contains_r840(s,"vision gate"))return DIAG_HUD;
    if(avp_diag_contains_r840(s,"fallback")||avp_diag_contains_r840(s,"reject")||avp_diag_contains_r840(s,"context")||avp_diag_contains_r840(s,"renderer")||avp_diag_contains_r840(s,"shader"))return DIAG_RENDER;
    if(avp_diag_contains_r840(s,"modal")||avp_diag_contains_r840(s,"pause")||avp_diag_contains_r840(s,"terminal")||avp_diag_contains_r840(s,"transition")||avp_diag_contains_r840(s,"fade")||avp_diag_contains_r840(s,"computer"))return DIAG_MODAL;
    if(avp_diag_contains_r840(s,"HUD")||avp_diag_contains_r840(s,"tracker")||avp_diag_contains_r840(s,"automap")||avp_diag_contains_r840(s,"vision")||avp_diag_contains_r840(s,"VMODE")||avp_diag_contains_r840(s,"AWA"))return DIAG_HUD;
    if(avp_diag_contains_r840(s,"texture")||avp_diag_contains_r840(s,"artwork")||avp_diag_contains_r840(s,"bank")||avp_diag_contains_r840(s,"mipmap")||avp_diag_contains_r840(s,"scene stream")||avp_diag_contains_r840(s,"scene dirty")||avp_diag_contains_r840(s,"foreground")||avp_diag_contains_r840(s,"RGBA weapons")||avp_diag_contains_r840(s,"level raster")||avp_diag_contains_r840(s,"wall early"))return DIAG_ART;
    if(avp_diag_contains_r840(s,"audio")||avp_diag_contains_r840(s,"sound")||avp_diag_contains_r840(s,"FullSynth")||avp_diag_contains_r840(s,"JERRY"))return DIAG_AUDIO;
    if(avp_diag_contains_r840(s,"tick")||avp_diag_contains_r840(s,"input")||avp_diag_contains_r840(s,"campaign")||avp_diag_contains_r840(s,"Cheat:")||avp_diag_contains_r840(s,"species")||avp_diag_contains_r840(s,"simulation")||avp_diag_contains_r840(s,"level switch"))return DIAG_GAME;
    if(avp_diag_contains_r840(s,"OpenGL")||avp_diag_contains_r840(s,"Vulkan"))return DIAG_RENDER;
    return DIAG_GENERAL;
}
static inline int avp_diag_path_r840(char *out,size_t cap,const char *settings){
    const char *slash=strrchr(settings,'/'),*back=strrchr(settings,'\\');
    if(back&&(!slash||back>slash))slash=back;
    size_t n=slash?(size_t)(slash-settings)+1u:0u;
    static const char tail[]="diagnostics.log";
    /* Refuse an unresolved executable directory instead of silently writing in CWD. */
    if(!n||n+sizeof(tail)>cap)return 0;
    memcpy(out,settings,n);memcpy(out+n,tail,sizeof(tail));return 1;
}
static inline void avp_diag_stop_r840(AvpDiagR840 *d){
    if(d->file){if(fputs("--- end diagnostics session ---\n",d->file)<0)d->failed=1;if(fclose(d->file)!=0)d->failed=1;d->file=NULL;}
}
static inline int avp_diag_start_r840(AvpDiagR840 *d,const char *settings,unsigned mask,uint64_t now){
    if(d->file)return 1;
    memset(d,0,sizeof(*d));d->mask=mask&DIAG_ALL;d->start_ns=d->window_ns=now;
    if(!avp_diag_path_r840(d->path,sizeof(d->path),settings)||(d->file=fopen(d->path,"a"))==NULL){d->failed=1;return 0;}
    time_t stamp=time(NULL);
    fprintf(d->file,"\n--- AVP PC R872 diagnostics session (Unix time %lld, mask 0x%02x) ---\n",(long long)stamp,d->mask);
    if(fflush(d->file)!=0){d->failed=1;avp_diag_stop_r840(d);return 0;}
    return 1;
}
static inline void avp_diag_vrecord_r840(AvpDiagR840 *d,unsigned cat,uint64_t now,const char *fmt,va_list ap){
    if(!d->file||!(d->mask&cat))return;
    double ms=now>=d->start_ns?(double)(now-d->start_ns)/1e6:0.;
    if(fprintf(d->file,"[%12.3f ms] ",ms)<0||vfprintf(d->file,fmt,ap)<0)d->failed=1;
}
static inline void avp_diag_record_r840(AvpDiagR840 *d,unsigned cat,uint64_t now,const char *fmt,...){
    if(!d->file||!(d->mask&cat))return;
    va_list ap;va_start(ap,fmt);avp_diag_vrecord_r840(d,cat,now,fmt,ap);va_end(ap);
}
static inline void avp_diag_flush_r840(AvpDiagR840 *d){if(d->file&&fflush(d->file)!=0)d->failed=1;}
static inline void avp_diag_frame_r840(AvpDiagR840 *d,uint64_t now){
    if(d->last_frame_ns&&now>=d->last_frame_ns){uint64_t dt=now-d->last_frame_ns;d->samples++;d->sum_ns+=dt;if(dt>d->max_ns)d->max_ns=dt;d->over16+=dt>=16000000u;d->over33+=dt>=33000000u;d->over50+=dt>=50000000u;}
    d->last_frame_ns=now;
}
static inline void avp_diag_hud_sample_r840(AvpDiagR840 *d,unsigned kind,uint64_t ns){
    if(kind>=5u)return;
    d->hud_samples[kind]++;d->hud_ns[kind]+=ns;if(ns>d->hud_max_ns[kind])d->hud_max_ns[kind]=ns;
}
static inline void avp_diag_hud_summary_r840(AvpDiagR840 *d,uint64_t now){
    static const char *const names[]={"native","tracker","automap","AWA","compatibility/rejected"};
    for(unsigned i=0;i<5;i++)if(d->hud_samples[i]){
        avp_diag_record_r840(d,DIAG_HUD,now,"[HUD CPU preparation] %s: %u views, mean %.3f ms, max %.3f ms (command capture/gates only; excludes GPU draws/readback).\n",names[i],d->hud_samples[i],d->hud_ns[i]/1e6/d->hud_samples[i],d->hud_max_ns[i]/1e6);
        d->hud_samples[i]=0;d->hud_ns[i]=d->hud_max_ns[i]=0;
    }
}
static inline void avp_diag_frame_summary_r840(AvpDiagR840 *d,uint64_t now){
    avp_diag_record_r840(d,DIAG_TIMING,now,"[Frame pacing] host-present gaps: %u samples, mean %.3f ms, max %.3f ms, >=16/33/50 ms %u/%u/%u (includes menu/modal gaps where sampled).\n",d->samples,d->samples?d->sum_ns/1e6/d->samples:0.,d->max_ns/1e6,d->over16,d->over33,d->over50);
    avp_diag_hud_summary_r840(d,now);
    d->samples=d->over16=d->over33=d->over50=0;d->sum_ns=d->max_ns=0;d->window_ns=now;
}
#endif
