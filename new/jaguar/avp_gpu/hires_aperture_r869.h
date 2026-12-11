#ifndef AVP_HIRES_APERTURE_R869_H
#define AVP_HIRES_APERTURE_R869_H
#include "hires_wall_sample.h"
#include "hires_window_mask.h"
#include "maze2_column.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
/* Immutable profile in native image columns; each opening is one vertical
 * interval, like retail MAZE2. The PC renderer alone uses this metadata. */
/* Multi-opening profiles append interval pairs after the legacy envelope. */
#define AVP_HR_MAX_RUNS_R892 8u
typedef struct AvpHiresApertureR869 {unsigned width; float *edges; unsigned runs_r892;} AvpHiresApertureR869;
typedef struct AvpHiresSpanR869 {double top,bottom; int col,shift;} AvpHiresSpanR869;
typedef struct AvpHiresLayoutR869 {AvpHiresSpanR869 spans[AVP_HR_MAX_RUNS_R892+1u]; unsigned count; double lo,hi; int visibility;} AvpHiresLayoutR869;
static inline int avp_hr_hole_r869(const uint8_t *rgb,const uint8_t *alpha,size_t i){
    return alpha?alpha[i]<128u:rgb[i*3u]<=12u&&rgb[i*3u+1u]<=12u&&rgb[i*3u+2u]<=12u;
}
/* Trace the central connected opening outward, ignoring isolated dark
 * bolts/stripes. Reject images without a substantial central opening. */
static inline int avp_hr_profile_r869(AvpHiresApertureR869 *p,const uint8_t *rgb,const uint8_t *alpha,unsigned w,unsigned h){
    if(!p||!rgb||!w||!h||w>4096u||h>4096u)return 0;
    float *e=(float*)calloc((size_t)w*2u,sizeof(float));if(!e)return 0;
    unsigned center=w/2u,seed=h/2u,lo=seed,hi=seed;
    if(!avp_hr_hole_r869(rgb,alpha,(size_t)seed*w+center)){free(e);return 0;}
    while(lo&&avp_hr_hole_r869(rgb,alpha,(size_t)(lo-1u)*w+center))--lo;
    while(hi<h&&avp_hr_hole_r869(rgb,alpha,(size_t)hi*w+center))++hi;
    if(hi-lo<h/4u){free(e);return 0;}
    e[2u*center]=(float)(128.0*lo/h-64.0);e[2u*center+1u]=(float)(128.0*hi/h-64.0);
    unsigned opened=1u;
    for(int dir=-1;dir<=1;dir+=2){unsigned prevlo=lo,prevhi=hi;
        for(int x=(int)center+dir;x>=0&&x<(int)w;x+=dir){
            unsigned bestlo=0,besthi=0,y=0;
            while(y<h){while(y<h&&!avp_hr_hole_r869(rgb,alpha,(size_t)y*w+(unsigned)x))++y;
                unsigned a=y;while(y<h&&avp_hr_hole_r869(rgb,alpha,(size_t)y*w+(unsigned)x))++y;
                if(a<prevhi&&y>prevlo&&y-a>besthi-bestlo){bestlo=a;besthi=y;}}
            if(besthi<=bestlo)break;
            e[2u*(unsigned)x]=(float)(128.0*bestlo/h-64.0);e[2u*(unsigned)x+1u]=(float)(128.0*besthi/h-64.0);
            prevlo=bestlo;prevhi=besthi;++opened;
        }
    }
    if(opened<w/4u){free(e);return 0;}
    free(p->edges);p->edges=e;p->width=w;p->runs_r892=0;return 1;
}
/* Explicit masks can contain disconnected openings, but the current portal
 * clip supports only one vertical interval per column. Reject multiple runs. */
static inline int avp_hr_explicit_profile_r870(AvpHiresApertureR869 *p,const uint8_t *rgb,const uint8_t *alpha,unsigned w,unsigned h){
    if(!p||!rgb||!w||!h||w>4096u||h>4096u)return 0;
    float *e=(float*)calloc((size_t)w*2u,sizeof(float));if(!e)return 0;
    unsigned opened=0;
    for(unsigned x=0;x<w;x++){
        unsigned lo=0,hi;
        while(lo<h&&!avp_hr_hole_r869(rgb,alpha,(size_t)lo*w+x))++lo;
        if(lo==h)continue;
        hi=lo;while(hi<h&&avp_hr_hole_r869(rgb,alpha,(size_t)hi*w+x))++hi;
        for(unsigned y=hi;y<h;y++)if(avp_hr_hole_r869(rgb,alpha,(size_t)y*w+x)){free(e);return 0;}
        e[2u*x]=(float)(128.0*lo/h-64.0);e[2u*x+1u]=(float)(128.0*hi/h-64.0);++opened;
    }
    if(!opened){free(e);return 0;}
    free(p->edges);p->edges=e;p->width=w;p->runs_r892=0;return 1;
}
/* Preserve separate transparent runs and the solid strands between them.
 * The envelope is only a coarse clip; actual opaque spans own depth. */
static inline int avp_hr_explicit_static_profile_r892(AvpHiresApertureR869 *p,const uint8_t *rgb,const uint8_t *alpha,unsigned w,unsigned h){
    if(!p||!rgb||!w||!h||w>4096u||h>4096u)return 0;
    unsigned maxruns=0;
    for(unsigned x=0;x<w;x++){
        unsigned runs=0;int was=0;
        for(unsigned y=0;y<h;y++){
            int hole=avp_hr_hole_r869(rgb,alpha,(size_t)y*w+x);
            if(hole&&!was)++runs;
            was=hole;
        }
        if(runs>AVP_HR_MAX_RUNS_R892)return 0;
        if(runs>maxruns)maxruns=runs;
    }
    if(maxruns<=1)return avp_hr_explicit_profile_r870(p,rgb,alpha,w,h);
    float *e=(float*)calloc((size_t)w*2u*(1u+maxruns),sizeof(float));
    if(!e)return 0;
    for(unsigned x=0;x<w;x++){
        float *runs=e+2u*w+(size_t)x*2u*maxruns;
        unsigned n=0,y=0;
        while(y<h){
            while(y<h&&!avp_hr_hole_r869(rgb,alpha,(size_t)y*w+x))++y;
            unsigned lo=y;
            while(y<h&&avp_hr_hole_r869(rgb,alpha,(size_t)y*w+x))++y;
            if(y<=lo)break;
            runs[2u*n]=(float)(128.0*lo/h-64.0);
            runs[2u*n+1u]=(float)(128.0*y/h-64.0);
            if(!n)e[2u*x]=runs[0];
            e[2u*x+1u]=runs[2u*n+1u];++n;
        }
    }
    free(p->edges);p->edges=e;p->width=w;p->runs_r892=maxruns;return 1;
}
static inline int avp_hr_static_cutout_r892(unsigned type){return type==3u||type==13u||type==14u||type==15u;}
static inline void avp_hr_edges_r869(const AvpHiresApertureR869 *p,double u,double *a,double *b){
    double f=u*p->width-0.5;int x=(int)floor(f),n=x+1;double t=f-floor(f);
    if(x<0)x=0;
    if(n<0)n=0;
    if(x>=(int)p->width)x=(int)p->width-1;
    if(n>=(int)p->width)n=(int)p->width-1;
    /* At a vertical edge use nearest coverage rather than inventing a
     * triangular opening through a solid jamb. */
    double l=p->edges[2*x],r=p->edges[2*x+1],nl=p->edges[2*n],nr=p->edges[2*n+1];
    if(r<=l||nr<=nl){if(t>=0.5){l=nl;r=nr;}}else{l+=(nl-l)*t;r+=(nr-r)*t;}
    *a=l;*b=r;
}
static inline void avp_hr_span_r869(AvpHiresLayoutR869 *g,double a,double b,int col,int shift){
    if(a<b&&g->count<AVP_HR_MAX_RUNS_R892+1u){AvpHiresSpanR869 *s=&g->spans[g->count++];s->top=a;s->bottom=b;s->col=col;s->shift=shift;}
}
/* The unoccupied half of a singles wall is empty space, not a portal. */
static inline int avp_hr_absent_single_r891(unsigned wall,double tc){
    if(((wall>>3)&15u)!=13u)return 0;
    int tx=(int)(tc*128.0),ref=(wall&128u)!=0;
    if(tx<0)tx=0;
    if(tx>127)tx=127;
    if(ref)tx=127-tx;
    return !avp_gpu_maze2_singles_source_col(tx,ref,NULL);
}
static inline double avp_hr_clamp_r869(double x,double a,double b){return x<a?a:x>b?b:x;}
/* Shared visibility, stationary frame and moving leaf layout. Returns 0
 * for unsupported types, so retail geometry and missing masks stay intact. */
static inline int avp_hr_layout_r869(const AvpHiresApertureR869 *p,unsigned wall,unsigned open,double tc,AvpHiresLayoutR869 *g){
    unsigned type=(wall>>3)&15u;int ref=(wall&128u)!=0,tx=(int)(tc*128.0),moving;
    if(!p||!p->width||!p->edges||!(type==3u||type==4u||type==6u||(type>=9u&&type<=11u)||type>=13u))return 0;
    if(tx<0)tx=0;
    if(tx>127)tx=127;
    if(ref)tx=127-tx;
    memset(g,0,sizeof(*g));g->lo=-64;g->hi=64;
    if(type==13u&&!avp_gpu_maze2_singles_source_col(tx,ref,&tx)){g->visibility=1;return 1;}
    if(type==6u&&!avp_gpu_maze2_centered_door_source_col(tx,(uint8_t)open,&tx)){g->visibility=1;return 1;}
    double u=avp_gpu_hires_wall_u(tx,tc,ref,type==13u);
    if(p->runs_r892){
        if(!avp_hr_static_cutout_r892(type)||p->runs_r892>AVP_HR_MAX_RUNS_R892)return 0;
        /* Nearest column avoids interpolating incompatible hole topology. */
        unsigned x=(unsigned)(u*p->width);if(x>=p->width)x=p->width-1u;
        const float *runs=p->edges+2u*p->width+(size_t)x*2u*p->runs_r892;
        double last=-64;g->lo=g->hi=0;
        for(unsigned i=0;i<p->runs_r892;i++){
            double a=runs[2u*i],b=runs[2u*i+1u];if(b<=a)break;
            avp_hr_span_r869(g,last,a,tx,0);
            if(!i)g->lo=a;
            g->hi=b;last=b;
        }
        avp_hr_span_r869(g,last,64,tx,0);
        g->visibility=g->hi>g->lo?2:0;return 1;
    }
    double a,b;avp_hr_edges_r869(p,u,&a,&b);
    if(b<=a){avp_hr_span_r869(g,-64,64,tx,0);return 1;}
    avp_hr_span_r869(g,-64,a,tx,0);avp_hr_span_r869(g,b,64,tx,0);
    g->lo=a;g->hi=b;
    if(type==4u&&avp_gpu_maze2_centered_door_source_col(tx,(uint8_t)open,&moving)){
        avp_hr_span_r869(g,a,b,moving,0);g->hi=g->lo;
    }else if(type==9u||type==10u){
        g->lo=avp_hr_clamp_r869(b-(double)open,a,b);avp_hr_span_r869(g,a,g->lo,tx,(int)open);
    }else if(type==11u){
        g->lo=avp_hr_clamp_r869(12.0-(double)open,a,b);g->hi=avp_hr_clamp_r869(12.0+(double)open,a,b);
        avp_hr_span_r869(g,a,g->lo,tx,(int)open);avp_hr_span_r869(g,g->hi,b,tx,-(int)open);
    }
    g->visibility=g->hi>g->lo?2:0;return 1;
}
/* Match the texture's pixel-centre sampling, not integer Jaguar edge ceil. */
static inline int avp_hr_edge_r869(int base,int height,double y){
    return base+(int)ceil((y+64.0)*height/128.0-0.5);
}
#endif
