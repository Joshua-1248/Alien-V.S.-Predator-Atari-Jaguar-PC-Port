/* Exact R573 native span versus R574, including invalid suffix guard bytes. */
#define main r562_main
#include "test_native_floor_r562.c"
#undef main
#include "ref_native_floor_r573.h"
static __attribute__((noinline)) void old_span(AvpNativeCrySurface *s,size_t first,unsigned width,unsigned ceil,double wx,double wy,double dx,double dy){avp_test_r573_native_floor_span(s,first,width,map,64,64,ceil,wx,wy,dx,dy,bindings,rotations,shades,lut);}
static void reset(void){for(unsigned i=0;i<N;i++){r1[i]=r2[i]=random_u();w1[i]=w2[i]=(u16)random_u();}for(unsigned i=0;i<sizeof v1;i++)v1[i]=v2[i]=(u8)random_u();}
int main(void){
 r562_main(1,(char*[]){"test",NULL});
 /* r562_main's bindings were local; replace them with live fixtures. */
 AvpGpuRgbImage native={128,128,rgbdata,tex,NULL},replacement={73,91,rgbdata,NULL,NULL},partial={128,128,rgbdata,tex,alpha},malformed={0,0,NULL,NULL,NULL};
 for(unsigned i=0;i<4;i++)bindings[i]=&native;bindings[4]=&replacement;bindings[5]=&partial;bindings[6]=&malformed;
 const double p[]={-100,-1,-0.0,0,0.1,31.5,63.999,64,65,100,NAN,INFINITY,-INFINITY};
 const double d[]={-.25,-.002,-0.0,0,.002,.25,NAN,INFINITY,-INFINITY};
 size_t pixels=0,cases=0;
 for(unsigned i=0;i<sizeof p/sizeof *p;i++)for(unsigned j=0;j<sizeof p/sizeof *p;j++)for(unsigned k=0;k<sizeof d/sizeof *d;k++)for(unsigned l=0;l<sizeof d/sizeof *d;l++){
  unsigned first=random_u()%32,width=1+random_u()%2560,ceil=cases&1;reset();old_span(&a,first,width,ceil,p[i],p[j],d[k],d[l]);candidate(&b,first,width,ceil,p[i],p[j],d[k],d[l]);
  assert(!memcmp(r1,r2,sizeof r1));assert(!memcmp(w1,w2,sizeof w1));assert(!memcmp(v1,v2,sizeof v1));pixels+=width;cases++;
 }
 printf("PASS %zu exact R573 span comparisons, %zu requested pixels; all RGB/CRY/validity/guards identical\n",cases,pixels);
 if(!getenv("NO_BENCH")){
  const double poses[][4]={{-20,32,-.002,0},{32,32,.1,.1},{32,32,.002,.002},{-2,32,.01,0}};
  memset(map,0,sizeof map);
  for(unsigned k=0;k<4;k++){double best[2]={1e9,1e9};for(unsigned rep=0;rep<3;rep++)for(unsigned n=0;n<2;n++){
   double t=now();for(unsigned i=0;i<10000;i++){if(n)candidate(&b,0,2560,i&1,poses[k][0],poses[k][1],poses[k][2],poses[k][3]);else old_span(&a,0,2560,i&1,poses[k][0],poses[k][1],poses[k][2],poses[k][3]);}double dt=now()-t;if(dt<best[n])best[n]=dt;
  }printf("case %u R573 %.3f ns/row R574 %.3f ns/row %.3fx\n",k,best[0]*1e5,best[1]*1e5,best[0]/best[1]);}
 }
 return 0;
}
