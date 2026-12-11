#define _POSIX_C_SOURCE 200809L
#include "../src/pc_gl_scanline_snapshot_r744.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint32_t seed=0x74412345u;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void old(const AvpPcScanlines*s,uint32_t*p,unsigned pitch,unsigned w,unsigned h){avp_scanline_apply(s,p,pitch,w,h);}
static void newer(const AvpPcScanlines*s,uint32_t*p,unsigned pitch,unsigned w,unsigned h){avp_gl_scanline_snapshot_apply_r744(s,p,pitch,w,h);}
static void verify(AvpPcScanlines s,unsigned w,unsigned h,unsigned pad){unsigned p=w+pad;size_t n=(size_t)p*h+8;uint32_t*a=malloc(n*4),*b=malloc(n*4);if(!a||!b)abort();for(size_t i=0;i<n;i++)a[i]=rnd();memcpy(b,a,n*4);old(&s,a+1,p,w,h);newer(&s,b+1,p,w,h);if(memcmp(a,b,n*4)){fprintf(stderr,"Mismatch style=%u t=%u s=%u w=%u h=%u\n",s.style,s.thickness,s.spacing,w,h);abort();}
#if defined(__SSE2__) && defined(__x86_64__)
/* Also verify split row ranges against the reference. */
for(size_t i=0;i<n;i++)a[i]=rnd();memcpy(b,a,n*4);old(&s,a+1,p,w,h);unsigned split=h/3;avp_micro_scanline_apply_cycle_rows_r614(&s,b+1,p,w,h,1,split,h);avp_micro_scanline_apply_cycle_rows_r614(&s,b+1,p,w,h,1,0,split);if(memcmp(a,b,n*4))abort();
#endif
free(a);free(b);}
int main(int argc,char**argv){(void)argv;if(argc>1){unsigned w=1920,h=1080,p=w;size_t n=(size_t)p*h;uint32_t*a=malloc(n*4),*b=malloc(n*4);if(!a||!b)abort();for(size_t i=0;i<n;i++)a[i]=rnd();for(unsigned st=0;st<12;st++){AvpPcScanlines s={1,st,3,4,55,2};double t[2][3];for(unsigned r=0;r<3;r++)for(unsigned k=0;k<2;k++){unsigned opt=(r+k)%2;double elapsed=0;for(unsigned j=0;j<10;j++){memcpy(b,a,n*4);double z=now();if(opt)newer(&s,b,p,w,h);else old(&s,b,p,w,h);elapsed+=now()-z;}t[opt][r]=elapsed*100;}for(unsigned k=0;k<2;k++)for(unsigned i=0;i<3;i++)for(unsigned j=i+1;j<3;j++)if(t[k][j]<t[k][i]){double x=t[k][i];t[k][i]=t[k][j];t[k][j]=x;}printf("style=%u scalar_ms=%.3f snapshot_ms=%.3f\n",st,t[0][1],t[1][1]);}free(a);free(b);return 0;}
unsigned n=0;for(unsigned st=0;st<12;st++)for(unsigned t=1;t<=16;t++)for(unsigned sp=1;sp<=16;sp++){AvpPcScanlines s={1,st,t,sp,1+rnd()%100,rnd()%32};verify(s,65+rnd()%30,65+rnd()%15,rnd()%7);n++;}for(unsigned i=0;i<2000;i++){AvpPcScanlines s={rnd()%3,rnd()%15,rnd()%18,rnd()%18,rnd()%103,rnd()%34};verify(s,1+rnd()%125,1+rnd()%100,rnd()%8);n++;}for(unsigned st=0;st<12;st++){AvpPcScanlines s={1,st,3,4,55,2};verify(s,608,456,3);verify(s,1920,1080,3);n+=2;}printf("PASS %u cases, exact full buffers and split rows\n",n);return 0;}
