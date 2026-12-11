#include "jaguar/avp_gpu/texture_filter.h"
#define plan_candidate avp_filter_plan_r631
AvpFilterPlan avp_r630_plan_reference(const AvpGpuRgbImage *,const AvpFilterImage *,AvpFilterDerivatives,unsigned,unsigned);
static int equal_plan(AvpFilterPlan a,AvpFilterPlan b){return a.level==b.level && a.taps==b.taps && a.bilinear==b.bilinear && a.du==b.du && a.dv==b.dv;}
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>
static uint32_t seed=630u;
static uint32_t rnd(void){seed=seed*1664525u+1013904223u;return seed;}
static double f(void){return (double)(rnd()>>8)/8388608.-1.;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static volatile unsigned sink;
int main(void){
 AvpGpuRgbImage s={512,512,NULL,NULL,NULL};AvpFilterImage m={0};m.levels=10;
 unsigned long long n=0;for(unsigned i=0;i<1000000;i++){
  s.width=128+(rnd()%3969);s.height=128+(rnd()%3969);double scale=ldexp(1.,(int)(rnd()%41)-20);
  AvpFilterDerivatives d={f()*scale,f()*scale,f()*scale,f()*scale};unsigned mode=rnd()%3,aniso=2u+(rnd()%15u);
  AvpFilterPlan a=avp_filter_plan(&s,&m,d,mode,aniso),b=plan_candidate(&s,&m,d,mode,aniso);
  if(!equal_plan(a,b)||!equal_plan(a,avp_r630_plan_reference(&s,&m,d,mode,aniso)))abort();n++;
 }
 /* Explicit thresholds, zero, subnormal, huge and nonfinite footprints. */
 const double edges[]={0.,-0.,0x1p-1074,1e-140,0.001,0.5,0.999999999, nextafter(1.,0.),1.,nextafter(1.,2.),sqrt(2.),2.,4.,16.,1e140,INFINITY,NAN};
 s.width=s.height=128;
 for(unsigned a=0;a<sizeof(edges)/sizeof(edges[0]);a++)for(unsigned b=0;b<sizeof(edges)/sizeof(edges[0]);b++)for(unsigned mode=0;mode<3;mode++)for(unsigned af=0;af<=16;af++)for(unsigned chain=0;chain<2;chain++){
  AvpFilterDerivatives q={edges[a]/128.,0.,0.,edges[b]/128.};
  AvpFilterPlan x=avp_filter_plan(&s,chain?&m:NULL,q,mode,af),y=plan_candidate(&s,chain?&m:NULL,q,mode,af);
  if(!equal_plan(x,y)||!equal_plan(x,avp_r630_plan_reference(&s,chain?&m:NULL,q,mode,af)))abort();n++;
 }
 printf("PASS %llu plan comparisons\n",n);
 enum {N=32768};AvpFilterDerivatives *d=malloc(N*sizeof(*d));s.width=s.height=128;
 for(unsigned p=0;p<3;p++){
  for(unsigned i=0;i<N;i++){double k=(p==0?0.003:p==1?0.05:(i%3==0?0.003:0.05));d[i]=(AvpFilterDerivatives){f()*k,f()*k,f()*k,f()*k};}
  double best[2]={1e9,1e9};for(unsigned r=0;r<6;r++)for(unsigned j=0;j<2;j++){
   unsigned v=(r+j)&1u,acc=0;double start=now();
   for(unsigned k=0;k<24;k++)for(unsigned i=0;i<N;i++){AvpFilterPlan a=v?plan_candidate(&s,&m,d[i],2,8):avp_r630_plan_reference(&s,&m,d[i],2,8);acc+=a.level+a.taps;}
   double dt=now()-start;if(dt<best[v])best[v]=dt;sink=acc;
  }printf("pattern=%u old=%.3f ms candidate=%.3f ms %.3fx\n",p,1000*best[0],1000*best[1],best[0]/best[1]);
 }free(d);return 0;
}
