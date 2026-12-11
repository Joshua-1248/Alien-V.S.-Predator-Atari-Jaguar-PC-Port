#define _POSIX_C_SOURCE 200809L
#define avp_micro_point_floor_row_scalar r615_scalar
#define avp_micro_point_floor_row_block r615_block
#define avp_micro_point_floor_row_impl baseline_row
#define avp_micro_point_floor_row baseline_wrapper
#define avp_micro_floor_defer_color_clear baseline_defer
#include "point_floor_row_r615.h"
#undef AVP_MICRO_POINT_FLOOR_ROW_H
#undef avp_micro_point_floor_row_scalar
#undef avp_micro_point_floor_row_block
#undef avp_micro_point_floor_row_impl
#undef avp_micro_point_floor_row
#undef avp_micro_floor_defer_color_clear
#include "../point_floor_row.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
static u32 rgb[65536],a[3842],b[3842];
static u16 tex[8][16384];static u8 maze[64*64*8],shades[256];
static const AvpGpuRgbImage *textures[256];static unsigned rotations[256];
static AvpGpuRgbImage imgs[8];static unsigned rng=0x515ac171u;
static unsigned next(void){return rng=rng*1664525u+1013904223u;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static unsigned long long count,cases;
static void check(unsigned w,double wx,double wy,double dx,double dy,unsigned c,int clear){
 for(unsigned i=0;i<w+2;i++)a[i]=b[i]=0x12345678u;
 baseline_row(a+1,w,maze,64,64,c,wx,wy,dx,dy,textures,rotations,shades,rgb,clear);
 avp_micro_point_floor_row_impl(b+1,w,maze,64,64,c,wx,wy,dx,dy,textures,rotations,shades,rgb,clear);
 if(memcmp(a,b,(w+2)*sizeof *a)){fprintf(stderr,"mismatch w=%u xy=%a,%a step=%a,%a c=%u clear=%d\n",w,wx,wy,dx,dy,c,clear);abort();}count+=w+2;cases++;
}
typedef void (*Row)(u32 *,unsigned,const u8 *,unsigned,unsigned,unsigned,double,double,double,double,const AvpGpuRgbImage *const *,const unsigned *,const u8 *,const u32 *,int);
static volatile u32 sink;
static double bench(Row row,unsigned w,unsigned kind,u32 *hash){
 double t=now();u32 sum=0;
 for(unsigned k=0;k<7000;k++){
  double dx=(k&1?1:-1)*(.00011+(k%97)*.00005),dy=(k&2?1:-1)*(.00019+(k%83)*.000037);
  if(kind==1){dx*=8;dy*=8;}if(kind==2){dx*=.125;dy*=.125;}if(kind==3){dx*=64;dy*=64;}
  double wx=31.125+(k%53)*0.01,wy=32.25+(k%47)*0.01;
  row(b,w,maze,64,64,(k>>2)&1,wx,wy,dx,dy,textures,rotations,shades,rgb,1);
  sum=(sum*16777619u)^b[k%w];
 }sink^=sum;*hash=sum;return now()-t;
}
int main(int argc,char **argv){
 for(unsigned i=0;i<65536;i++)rgb[i]=next();
 for(unsigned i=0;i<8;i++){imgs[i].width=imgs[i].height=128;imgs[i].cry16=tex[i];for(unsigned j=0;j<16384;j++)tex[i][j]=(u16)(next()>>16);}
 for(unsigned i=0;i<sizeof maze;i++)maze[i]=(u8)(next()>>24);
 for(unsigned i=0;i<256;i++){textures[i]=i%13?&imgs[i%8]:NULL;rotations[i]=i%4;shades[i]=(u8)(next()>>24);}
 if(argc==1){
 for(unsigned k=0;k<40000;k++){
  unsigned w=1+(next()>>16)%3840;
  double wx=(next()%68)-2.0+(next()>>8)/16777216.0,wy=(next()%68)-2.0+(next()>>8)/16777216.0;
  double dx=((double)(next()>>8)-8388608.0)/71353651.0,dy=((double)(next()>>8)-8388608.0)/71353651.0;
  if(k%3==0){dx/=128;dy/=128;}if(k%11==0)dx=0x1p-33;
  if(k%13==0)dy=-0x1p-32;
  if(k%17==0)dx=0x1p24;
  if(k%19==0)dy=-0x1p24;
  if(k%23==0)dx=nextafter(0.0,1.0);
  if(k%29==0)dy=0.0;
  if(k%31==0)wx=nextafter(floor(wx),-INFINITY);
  if(k%37==0)wy=nextafter(floor(wy),INFINITY);
  check(w,wx,wy,dx,dy,(k>>1)&1,(k>>2)&1);
 }
 for(unsigned t=0;t<8192;t++)for(unsigned j=0;j<3;j++)for(unsigned dir=0;dir<4;dir++){
  double q=t/128.0;if(j==0)q=nextafter(q,-INFINITY);if(j==2)q=nextafter(q,INFINITY);
  check(63,q,31.75,(dir&1?-1:1)/4096.0,(dir&2?-1:1)/2048.0,dir&1,dir>>1);
 }
 /* R516: width cutoff, fine-step cutoff, and exact fourth-add cell exits. */
 const unsigned edge_widths[]={1279,1280,1439,1440,1441,1920,2560};
 const double edge_steps[]={0x1p-12, nextafter(0x1p-7,0.0),0x1p-7,nextafter(0x1p-7,INFINITY)};
 for(unsigned w=0;w<sizeof edge_widths/sizeof *edge_widths;w++)
 for(unsigned i=0;i<sizeof edge_steps/sizeof *edge_steps;i++)
 for(unsigned j=0;j<sizeof edge_steps/sizeof *edge_steps;j++)
 for(unsigned dir=0;dir<4;dir++)for(unsigned k=0;k<3;k++)for(unsigned clear=0;clear<2;clear++){
   const double dx=(dir&1?-1.0:1.0)*edge_steps[i];
   const double dy=(dir&2?-1.0:1.0)*edge_steps[j];
   double wx=32.0-4.0*dx,wy=33.0-4.0*dy;
   if(k==0){wx=nextafter(wx,-INFINITY);wy=nextafter(wy,-INFINITY);}
   if(k==2){wx=nextafter(wx,INFINITY);wy=nextafter(wy,INFINITY);}
   check(edge_widths[w],wx,wy,dx,dy,dir&1,clear);
 }
 /* Force all three rotations over long high-resolution fine-step rows,
  * including both ceiling/floor, all directions, holes, and cell boundaries. */
 for(unsigned rot=1;rot<=3;rot++){
  for(unsigned i=0;i<256;i++){rotations[i]=rot;textures[i]=i%13?&imgs[i%8]:NULL;}
  for(unsigned k=0;k<1200;k++){
   const unsigned w=(unsigned[]){1439,1440,1920,2560,3440,3840}[k%6];
   double dx=(k&1?-1.:1.)*(0x1p-13+(k%97)*0x1p-17);
   double dy=(k&2?-1.:1.)*(0x1p-12+(k%83)*0x1p-18);
   double wx=31.0-4*dx,wy=32.0-4*dy;
   if(k%3==0){wx=nextafter(wx,-INFINITY);wy=nextafter(wy,INFINITY);}
   if(k%5==0){wx=nextafter(wx,INFINITY);wy=nextafter(wy,-INFINITY);}
   if(k%11==0)dx=0x1p-32;
   if(k%13==0)dy=-0x1p-7;
   if(k%17==0)dx=nextafter(0x1p-7,INFINITY);
   if(k%19==0)dy=0.;
   if(k%23==0)dx=NAN;
   check(w,wx,wy,dx,dy,(k>>2)&1,(k>>3)&1);
  }
 }
 printf("PASS: %llu cases, %llu R615 parity pixels/guards\n",cases,count);
 }else{
  (void)argv;for(unsigned i=0;i<256;i++){textures[i]=&imgs[i%8];rotations[i]=0;}
  const unsigned widths[]={1920,2560,3840};
  for(unsigned rot=0;rot<5;rot++){
  for(unsigned i=0;i<256;i++)rotations[i]=rot==4?i%4:rot;
  for(unsigned k=0;k<3;k++)for(unsigned kind=0;kind<3;kind++){
   u32 h[4];double a1=bench(baseline_row,widths[k],kind,&h[0]),b1=bench(avp_micro_point_floor_row_impl,widths[k],kind,&h[1]),b2=bench(avp_micro_point_floor_row_impl,widths[k],kind,&h[2]),a2=bench(baseline_row,widths[k],kind,&h[3]);assert(h[0]==h[1]&&h[0]==h[2]&&h[0]==h[3]);
   printf("rot=%u width=%u kind=%u old=%.6f/%.6f new=%.6f/%.6f ratio=%.3fx hash=%08x\n",rot,widths[k],kind,a1,a2,b1,b2,(a1+a2)/(b1+b2),h[0]);fflush(stdout);
  }
 }}return 0;
}
