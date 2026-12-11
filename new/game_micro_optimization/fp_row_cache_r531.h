#ifndef AVP_FP_ROW_CACHE_R531_H
#define AVP_FP_ROW_CACHE_R531_H
#include "fp_wide_r529.h"
/* Two phases share one content key and a bounded pixel arena. Phase zero
 * grows from the front, phase one from the back. Oversized phases use the
 * established renderer, without repeatedly rebuilding a rejected key. */
#define AVP_R531_PIXELS 240000u
#define AVP_R531_RUNS 2048u
typedef struct { uint16_t x,n; uint32_t offset; } AvpR531Run;
typedef struct {
    unsigned ready,failed,used;
    unsigned row[241];
    AvpR531Run run[AVP_R531_RUNS];
} AvpR531Phase;
typedef struct {
    unsigned center,sw,sh,valid;
    uint8_t source[320u*240u],palette[208u*3u];
    AvpR531Phase phase[2];
    uint32_t pixels[AVP_R531_PIXELS];
} AvpR531Cache;
static inline int avp_r531_cached_draw(AvpR531Cache *c,uint32_t *dst,unsigned dw,unsigned dh,
    const uint8_t *sprite,size_t bytes,int sw,int sh,const uint8_t pal[208][3],
    unsigned pc,int nx,int ny)
{
    if(!c||!dst||!sprite||!pal||!dw||(dh!=1080u&&dh!=1440u)||
       sw<=0||sw>320||sh<=0||sh>240||pc!=208u||bytes<(size_t)sw*sh)return 0;
    unsigned cw=avp_host_wide_center_width(dh);
    if(cw>dw)return 0;
    /* Use nonnegative modular phase, including negative authored offsets. */
    unsigned phase=dh==1080u?(unsigned)nx&1u:0u;
    size_t count=(size_t)sw*sh;
    if(!c->valid||c->center!=cw||c->sw!=(unsigned)sw||c->sh!=(unsigned)sh||
       memcmp(c->source,sprite,count)||memcmp(c->palette,pal,pc*3u)){
        c->center=cw;c->sw=(unsigned)sw;c->sh=(unsigned)sh;
        memcpy(c->source,sprite,count);memcpy(c->palette,pal,pc*3u);
        for(unsigned i=0;i<2;i++)c->phase[i].ready=c->phase[i].failed=c->phase[i].used=0;
        c->valid=1;return 0;
    }
    AvpR531Phase *p=c->phase+phase;
    if(p->failed)return 0;
    if(!p->ready){
        unsigned xe[321],nr=0,np=0;
        unsigned limit=AVP_R531_PIXELS-c->phase[phase^1u].used;
        unsigned base=(unsigned)avp_fp_wide_ceil_div((int64_t)phase*cw,320);
        for(int x=0;x<=sw;x++)xe[x]=(unsigned)avp_fp_wide_ceil_div((int64_t)(phase+(unsigned)x)*cw,320)-base;
        uint32_t colors[208];
        for(unsigned i=1;i<pc;i++)colors[i]=((uint32_t)pal[i][0]<<16)|((uint32_t)pal[i][1]<<8)|pal[i][2];
        for(int y=0;y<sh;y++){
            p->row[y]=nr;
            const uint8_t *s=sprite+(size_t)y*sw;
            for(int x=0;x<sw;){
                if(!s[x]||s[x]>=pc){x++;continue;}
                int first=x;
                do{x++;}while(x<sw&&s[x]&&s[x]<pc);
                unsigned start=xe[first],n=xe[x]-start;
                if(n>limit-np||nr>=AVP_R531_RUNS){p->failed=1;return 0;}
                unsigned off=phase?AVP_R531_PIXELS-np-n:np;
                unsigned at=off;
                for(int i=first;i<x;i++){
                    unsigned width=xe[i+1]-xe[i];
                    avp_r529_fill(c->pixels+at,width,colors[s[i]]);at+=width;
                }
                np+=n;
                p->run[nr++]=(AvpR531Run){(uint16_t)start,(uint16_t)n,off};
            }
        }
        p->row[sh]=nr;p->used=np;p->ready=1;
    }
    int64_t left=((int64_t)dw-cw)/2+avp_fp_wide_ceil_div((int64_t)nx*cw,320);
    unsigned y0=avp_fp_wide_clip_edge(avp_fp_wide_ceil_div((int64_t)ny*dh,228),dh);
    for(int sy=0;sy<sh;sy++){
        unsigned y1=avp_fp_wide_clip_edge(avp_fp_wide_ceil_div(((int64_t)ny+sy+1)*dh,228),dh);
        if(y1>y0){
            for(unsigned r=p->row[sy];r<p->row[sy+1];r++){
                const AvpR531Run *s=p->run+r;
                int64_t start=left+s->x,end=start+s->n;
                unsigned x0=avp_fp_wide_clip_edge(start,dw),x1=avp_fp_wide_clip_edge(end,dw);
                if(x1>x0){const uint32_t *src=c->pixels+s->offset+(size_t)((int64_t)x0-start);
                    for(unsigned y=y0;y<y1;y++)memcpy(dst+(size_t)y*dw+x0,src,(size_t)(x1-x0)*4u);
                }
            }
        }
        y0=y1;
    }
    return 1;
}
#endif
