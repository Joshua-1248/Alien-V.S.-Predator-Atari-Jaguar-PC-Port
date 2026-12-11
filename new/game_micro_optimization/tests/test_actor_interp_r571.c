#define _POSIX_C_SOURCE 200809L
#include "../../jaguar/avp_gpu/actor_interp_r571.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>
static uint32_t seed=0x571caffe;
static uint32_t rnd(void){seed=seed*1664525u+1013904223u;return seed;}
typedef struct {s32 px,py,x,y;} Sample;
static Sample make(unsigned mode){
    Sample s;
    s.px=(s32)(rnd()%8388608u)-4194304;s.py=(s32)(rnd()%8388608u)-4194304;
    s.x=s.px;s.y=s.py;
    if(mode==1||mode==2){s.x+=(s32)(rnd()%262145u)-131072;}
    if(mode==2){s.y+=(s32)(rnd()%262145u)-131072;}
    if(mode==3){s.x+=131073+(s32)(rnd()%100000u);s.y-=131073+(s32)(rnd()%100000u);}
    return s;
}
static void check(Sample s,double a){
    s32 x=s.x,y=s.y,ex=avp_presentation_interpolate_fixed(s.px,x,a,2L<<16),ey=avp_presentation_interpolate_fixed(s.py,y,a,2L<<16);
    avp_r571_actor_xy(s.px,s.py,&x,&y,a,1);assert(x==ex&&y==ey);
    x=s.x;y=s.y;avp_r571_actor_xy(s.px,s.py,&x,&y,a,0);assert(x==ex&&y==ey);
}
static double now(void){struct timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static volatile uint32_t sink;
static double bench(const Sample *s,unsigned opt){
    double start=now();uint32_t sum=0;
    for(unsigned k=0;k<20000;k++){
        double alpha=(k%1000)*0.001;
        for(unsigned i=0;i<300;i++){
            s32 x=s[i].x,y=s[i].y;
            if(opt)avp_r571_actor_xy(s[i].px,s[i].py,&x,&y,alpha,1);
            else {x=avp_presentation_interpolate_fixed(s[i].px,x,alpha,2L<<16);y=avp_presentation_interpolate_fixed(s[i].py,y,alpha,2L<<16);}
            sum+=(uint32_t)x+(uint32_t)y;
        }
    }
    sink=sum;return (now()-start)*1e9/6000000.0;
}
int main(void){
    const double a[]={-1.0,0.0,0.00001,.1,.375,.5,.99999,1.0,2.0,INFINITY,-INFINITY};
    for(unsigned i=0;i<1000000;i++){Sample s=make(i%4);check(s,(double)(rnd()%2000001u)/1000000.-.5);}
    for(unsigned i=0;i<sizeof(a)/sizeof(*a);i++)for(int d=-131074;d<=131074;d+=2){
        Sample s={-12345,54321,-12345+d,54321-d};check(s,a[i]);}
    puts("PASS 2,441,825 pose cases; 9,767,300 coordinate checks (micro on/off)");
    for(unsigned w=0;w<3;w++){
        Sample s[300];for(unsigned i=0;i<300;i++)s[i]=make(w==0?0:w==1?(i%10==0?2:0):2);
        double old=1e9,new=1e9;for(unsigned r=0;r<3;r++)for(unsigned pass=0;pass<2;pass++){
            unsigned opt=(r+pass)&1;double t=bench(s,opt);if(opt){if(t<new)new=t;}else if(t<old)old=t;
        }
        printf("%s old_ns=%.3f new_ns=%.3f ratio=%.3fx\n",w==0?"stationary":w==1?"10%% moving":"all moving",old,new,old/new);
    }
    return 0;
}
