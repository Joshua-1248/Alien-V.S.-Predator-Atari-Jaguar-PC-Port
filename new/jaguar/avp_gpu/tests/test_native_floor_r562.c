#include "../native_cry_floor_span_r562.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define N 2600
static u32 r1[N],r2[N],lut[65536];static u16 w1[N],w2[N],tex[16384];static u8 v1[(N+7)/8],v2[(N+7)/8],map[64*64*8],shades[256],rgbdata[128*128*3],alpha[128*128];
static const AvpGpuRgbImage *bindings[256];static unsigned rotations[256];
static AvpNativeCrySurface a={r1,w1,v1,N},b={r2,w2,v2,N};
static unsigned rng=123456;static unsigned random_u(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static __attribute__((noinline)) void baseline(AvpNativeCrySurface *s,size_t first,unsigned width,unsigned ceil,double wx,double wy,double dx,double dy){
 for(unsigned x=0;x<width;x++,wx+=dx,wy+=dy){int cx,cy;if(!avp_gpu_floor_valid_cell(wx,wy,64,64,&cx,&cy))continue;
 unsigned id=map[((size_t)cy*64+(unsigned)cx)*8+(ceil?4:5)];const AvpGpuRgbImage *t=bindings[id];if(!t)continue;
 int tx=(int)((wx-cx)*t->width),ty=(int)((wy-cy)*t->height),ox=tx,oy=ty;
 if(t->width==t->height)switch(rotations[id]){case 1:tx=oy;ty=t->height-1-ox;break;case 2:tx=t->width-1-ox;ty=t->height-1-oy;break;case 3:tx=t->width-1-oy;ty=ox;break;default:break;}
 if(t->cry16&&!t->alpha&&t->width>0&&t->height>0){u16 c=t->cry16[(size_t)ty*(unsigned)t->width+(unsigned)tx];avp_r557_store(s,first+x,(u16)((c&0xff00)|shades[c&255]),lut);}
 else{avp_native_cry_set_valid(s,first+x,0);s->rgb[first+x]=t->width>0&&t->height>0?avp_gpu_host_flat_sample_inbounds(t,(unsigned)tx,(unsigned)ty,shades,lut):0x005a462du;}}
}
static __attribute__((noinline)) void candidate(AvpNativeCrySurface *s,size_t first,unsigned width,unsigned ceil,double wx,double wy,double dx,double dy){avp_r562_native_floor_span(s,first,width,map,64,64,ceil,wx,wy,dx,dy,bindings,rotations,shades,lut);}
static double now(void){return (double)clock()/CLOCKS_PER_SEC;}
static double bench(int fast,unsigned kind){double start=now();
 for(unsigned i=0;i<10000;i++){double dx=kind==0?0.0:kind==1?.0037:.09,dy=kind==0?.0057:kind==1?-.0021:.06;double x=28.0+(i%31)*.01,y=32.0+(i%13)*.02;if(fast)candidate(&b,0,2560,i&1,x,y,dx,dy);else baseline(&a,0,2560,i&1,x,y,dx,dy);}return now()-start;}
int main(int argc,char **argv){(void)argv;AvpGpuRgbImage native={128,128,rgbdata,tex,NULL},replacement={73,91,rgbdata,NULL,NULL},partial={128,128,rgbdata,tex,alpha},malformed={0,0,NULL,NULL,NULL};
 for(unsigned i=0;i<65536;i++)lut[i]=random_u()&0xffffff;
 for(unsigned i=0;i<16384;i++)tex[i]=(u16)random_u();
 for(unsigned i=0;i<sizeof rgbdata;i++)rgbdata[i]=(u8)random_u();
 for(unsigned i=0;i<256;i++)shades[i]=(u8)(i>40?i-40:0);
 bindings[0]=bindings[1]=bindings[2]=bindings[3]=&native;bindings[4]=&replacement;bindings[5]=&partial;bindings[6]=&malformed;
 for(unsigned i=0;i<4;i++)rotations[i]=i;
 for(unsigned i=0;i<sizeof map;i++)map[i]=(u8)(random_u()%8);
 size_t checked=0;
 for(unsigned i=0;i<12000;i++){unsigned width=1+random_u()%2560,first=random_u()%32,ceil=i&1;double x=(int)(random_u()%7000)/100.0-3,y=(int)(random_u()%7000)/100.0-3,dx=(int)(random_u()%2001)/10000.0-.1,dy=(int)(random_u()%2001)/10000.0-.1;if(i%5==0)dx=0;if(i%7==0)dy=0;if(i%11==0)x=32;if(i%13==0)y=32;
  for(unsigned j=0;j<N;j++){r1[j]=r2[j]=random_u();w1[j]=w2[j]=(u16)random_u();}for(unsigned j=0;j<sizeof v1;j++)v1[j]=v2[j]=(u8)random_u();baseline(&a,first,width,ceil,x,y,dx,dy);candidate(&b,first,width,ceil,x,y,dx,dy);assert(!memcmp(r1,r2,sizeof r1));assert(!memcmp(w1,w2,sizeof w1));assert(!memcmp(v1,v2,sizeof v1));checked+=width;}
 printf("PASS %zu row pixels plus guards; full RGB, CRY and validity arrays match\n",checked);
 if(argc>1){memset(map,0,sizeof map);
 for(unsigned kind=0;kind<3;kind++){double old=bench(0,kind),fast=bench(1,kind),fast2=bench(1,kind),old2=bench(0,kind);assert(!memcmp(r1,r2,2560*4));assert(!memcmp(w1,w2,2560*2));printf("kind=%u baseline=%.6f/%.6f candidate=%.6f/%.6f speedup=%.3fx\n",kind,old,old2,fast,fast2,(old+old2)/(fast+fast2));}}
 return 0;}
