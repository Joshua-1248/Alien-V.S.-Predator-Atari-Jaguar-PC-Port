#ifndef AVP_FP_ROW_CACHE_R530_H
#define AVP_FP_ROW_CACHE_R530_H
#include "fp_wide_r529.h"
/* A one-entry, content-keyed cache of horizontal opaque runs. No background
 * pixels, pointers to decoded art, or simulation state are retained. At 1080p
 * horizontal phase repeats every two native columns; at 1440p every column.
 * Store un-clipped rows so integer weapon sway and different view widths do
 * not invalidate them. Vertical edges are evaluated afresh for every draw.
 * Capacity is fixed; a miss or oversized image uses the established path. */
#define AVP_R530_PIXELS (320u*240u*6u)
#define AVP_R530_RUNS (160u*240u)
typedef struct { uint16_t x,n; uint32_t offset; } AvpR530Run;
typedef struct {
    unsigned phase,center,pc,sw,sh,valid,ready;
    unsigned row[241];
    uint8_t source[320u*240u],palette[208u*3u];
    AvpR530Run run[AVP_R530_RUNS];
    uint32_t pixels[AVP_R530_PIXELS];
} AvpR530Cache;
/* 0 = caller must use previous renderer; 1 = cached draw completed.
 * First sight of a new key deliberately uses the old renderer, so a single
 * frame of animation never incurs horizontal expansion into the cache. */
static inline int avp_r530_cached_draw(AvpR530Cache *c,uint32_t *dst,unsigned dw,unsigned dh,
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
    if(!c->valid||c->center!=cw||c->phase!=phase||c->sw!=(unsigned)sw||c->sh!=(unsigned)sh||
       c->pc!=pc||memcmp(c->source,sprite,count)||memcmp(c->palette,pal,pc*3u)){
        c->center=cw;c->phase=phase;c->sw=(unsigned)sw;c->sh=(unsigned)sh;c->pc=pc;
        memcpy(c->source,sprite,count);memcpy(c->palette,pal,pc*3u);
        c->valid=1;c->ready=0;return 0;
    }
    if(!c->ready){
        unsigned xe[321],nr=0,np=0;
        unsigned base=(unsigned)avp_fp_wide_ceil_div((int64_t)phase*cw,320);
        for(int x=0;x<=sw;x++)xe[x]=(unsigned)avp_fp_wide_ceil_div((int64_t)(phase+(unsigned)x)*cw,320)-base;
        uint32_t colors[208];
        for(unsigned i=1;i<pc;i++)colors[i]=((uint32_t)pal[i][0]<<16)|((uint32_t)pal[i][1]<<8)|pal[i][2];
        for(int y=0;y<sh;y++){
            c->row[y]=nr;
            const uint8_t *s=sprite+(size_t)y*sw;
            for(int x=0;x<sw;){
                if(!s[x]||s[x]>=pc){x++;continue;}
                unsigned start=xe[x],off=np;
                do {unsigned n=xe[x+1]-xe[x];
                    if(np+n>AVP_R530_PIXELS){c->valid=0;return 0;}
                    avp_r529_fill(c->pixels+np,n,colors[s[x]]);np+=n;x++;
                }while(x<sw&&s[x]&&s[x]<pc);
                if(nr>=AVP_R530_RUNS){c->valid=0;return 0;}
                c->run[nr++]=(AvpR530Run){(uint16_t)start,(uint16_t)(xe[x]-start),off};
            }
        }
        c->row[sh]=nr;c->ready=1;
    }
    int64_t left=((int64_t)dw-cw)/2+avp_fp_wide_ceil_div((int64_t)nx*cw,320);
    unsigned y0=avp_fp_wide_clip_edge(avp_fp_wide_ceil_div((int64_t)ny*dh,228),dh);
    for(int sy=0;sy<sh;sy++){
        unsigned y1=avp_fp_wide_clip_edge(avp_fp_wide_ceil_div(((int64_t)ny+sy+1)*dh,228),dh);
        if(y1>y0){
            for(unsigned r=c->row[sy];r<c->row[sy+1];r++){
                const AvpR530Run *s=c->run+r;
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
