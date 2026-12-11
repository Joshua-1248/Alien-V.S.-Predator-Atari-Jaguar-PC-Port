/* R740: differential against archived R739 band implementation. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <time.h>
#include "../src/pc_gl_world_r704.h"
#include "pack_band_r739.inc"
static uint32_t seed=0x5fa12c3d;
static unsigned rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static void put(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static void make(uint8_t *p){put(p,rnd()%5?rnd()%AVP_WORLD_SCENE_IMAGE_SLOTS:UINT32_MAX);put(p+4,rnd()%8192);put(p+8,rnd()%8192);put(p+12,rnd()%511-255u);}
static AvpGLPackBand job(const uint8_t *wire,uint16_t *out,unsigned w,unsigned h,unsigned y0,unsigned y1,int compare){AvpGLPackBand b={0};b.wire=wire;b.packed=out;b.w=w;b.y0=y0;b.y1=y1;b.gx0=w;b.gy0=h;b.comparable=compare;return b;}
static void match(const uint8_t *wire,const uint16_t *initial,uint16_t *a,uint16_t *b,unsigned w,unsigned h,unsigned y0,unsigned y1,int compare,int valid){
 size_t bytes=(size_t)w*h*8;memcpy(a,initial,bytes);memcpy(b,initial,bytes);
 AvpGLPackBand x=job(wire,a,w,h,y0,y1,compare),y=job(wire,b,w,h,y0,y1,compare);
 avp_gl_world_pack_band_r739(&x);avp_gl_world_pack_band(&y);
 assert(x.ok==valid&&y.ok==valid);assert(!memcmp(a,b,bytes));
 if(valid)assert(x.gx0==y.gx0&&x.gx1==y.gx1&&x.gy0==y.gy0&&x.gy1==y.gy1);
}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void bench(void){unsigned w=1920,h=1080;size_t n=(size_t)w*h;uint8_t *a=malloc(n*16),*b=malloc(n*16);uint16_t *old=malloc(n*8),*cur=malloc(n*8);assert(a&&b&&old&&cur);for(size_t i=0;i<n;i++)make(a+i*16);
 for(unsigned m=0;m<5;m++){memcpy(b,a,n*16);unsigned coverage[]={0,1,25,75,100};for(size_t i=0;i<n;i++)if(rnd()%100<coverage[m])put(b+i*16+4,(avp_gl_world_le32(b+i*16+4)+1)%8192);
 AvpGLPackBand init=job(a,old,w,h,0,h,0);avp_gl_world_pack_band_r739(&init);memcpy(cur,old,n*8);
 double sums[2]={0};for(unsigned j=0;j<48;j++){const uint8_t *wire=j%2?a:b;for(unsigned k=0;k<2;k++){unsigned id=k^(j&1);AvpGLPackBand z=job(wire,id?cur:old,w,h,0,h,1);double t=now();if(id)avp_gl_world_pack_band(&z);else avp_gl_world_pack_band_r739(&z);sums[id]+=now()-t;assert(z.ok);}assert(!memcmp(old,cur,n*8));}printf("%u%% changed: R739 %.3f ms R740 %.3f ms (48 calls)\n",coverage[m],sums[0]*1000/48,sums[1]*1000/48);}
 free(a);free(b);free(old);free(cur);}
int main(int argc,char **argv){(void)argv;if(argc>1){bench();return 0;}unsigned cases=0;for(unsigned w=1;w<=67;w++){unsigned h=1+w%11;size_t n=(size_t)w*h;uint8_t *raw=malloc(n*16+1),*wire=raw+1;uint16_t *initial=malloc(n*8),*a=malloc(n*8),*b=malloc(n*8);assert(raw&&initial&&a&&b);for(size_t i=0;i<n;i++)make(wire+i*16);AvpGLPackBand z=job(wire,initial,w,h,0,h,0);avp_gl_world_pack_band_r739(&z);assert(z.ok);
 for(unsigned t=0;t<150;t++){unsigned y0=rnd()%h,y1=y0+1+rnd()%(h-y0);for(unsigned j=0;j<1+t%17;j++)make(wire+(rnd()%n)*16);match(wire,initial,a,b,w,h,y0,y1,1,1);cases++;match(wire,initial,a,b,w,h,y0,y1,0,1);cases++;size_t i=(size_t)y0*w+rnd()%((y1-y0)*w);unsigned k=t%4;uint8_t *p=wire+i*16+k*4;uint32_t save=avp_gl_world_le32(p);put(p,k==0?AVP_WORLD_SCENE_IMAGE_SLOTS:k==3?256:8192);match(wire,initial,a,b,w,h,y0,y1,1,0);cases++;put(p,save);memcpy(initial,a,n*8);}
 free(raw);free(initial);free(a);free(b);}printf("PASS %u valid/invalid band differential cases\n",cases);return 0;}
