#define _POSIX_C_SOURCE 200809L
#undef NDEBUG
#include "../gameplay_fade_r750.h"
#include "r754_baseline.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
static u8 q[131072];static u32 seed=0x7abc1243;
static u32 rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
/* Exact R753 baseline for differential testing and benchmark. */
static void old(const u32*s,u32*d,size_t n,u16 mod,const u8 *table,size_t len,int black){
    baseline_avp_gameplay_fade_serial_r750(s,d,n,mod,table,len,black);
}
static double ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.+t.tv_nsec/1e6;}
static __attribute__((noinline)) void run(int fast,const u32*s,u32*d,size_t n,u16 mod){if(fast)avp_gameplay_fade_serial_r750(s,d,n,mod,q,sizeof q,0);else old(s,d,n,mod,q,sizeof q,0);}
static void fill(u32*s,size_t n,unsigned pattern){for(size_t i=0;i<n;i++){
    switch(pattern){case 0:s[i]=rnd();break;case 1:s[i]=(i%7u?0u:0xff123456u);break;case 2:s[i]=0xff404040u;break;case 3:s[i]=0u;break;case 4:s[i]=(rnd()&0xff000000u)|((u32)(i%16u)*0x111111u);break; default:if(i%(pattern==5?8u:32u)==0)s[i]=rnd();else s[i]=(s[i-1]&0xffffffu)|(rnd()&0xff000000u);break;}
}}
int main(int argc,char**argv){(void)argv;const size_t max=262145;u32 *s=malloc((max+2)*4),*a=malloc((max+2)*4),*b=malloc((max+2)*4),*saved=malloc((max+2)*4);assert(s&&a&&b&&saved);for(size_t i=0;i<sizeof q;i++)q[i]=(u8)rnd();
 const size_t sizes[]={0,1,1023,1024,32768,65535,65536,65537,72960,76800,131071,262143,262144,262145};
 if(argc>1){for(unsigned pattern=0;pattern<7;pattern++){fill(s,max+2,pattern);for(unsigned k=4;k<13;k++){const size_t n=sizes[k];double t[2][7];for(unsigned r=0;r<7;r++)for(unsigned j=0;j<2;j++){unsigned f=(r+j)&1;double start=ms();for(unsigned i=0;i<12;i++)run(f,s+1,f?b:a,n,0x00f0);t[f][r]=(ms()-start)/12;}assert(!memcmp(a,b,n*4));for(unsigned f=0;f<2;f++)for(unsigned i=0;i<7;i++)for(unsigned j=i+1;j<7;j++)if(t[f][i]>t[f][j]){double x=t[f][i];t[f][i]=t[f][j];t[f][j]=x;}printf("pattern=%u pixels=%zu old=%.5f new=%.5f ms\n",pattern,n,t[0][3],t[1][3]);}}}
 else {unsigned cases=0;unsigned long long words=0;for(unsigned p=0;p<7;p++){fill(s,max+2,p);memcpy(saved,s,(max+2)*4);for(unsigned k=0;k<sizeof sizes/sizeof *sizes;k++)for(unsigned j=0;j<12;j++){size_t n=sizes[k];u16 m=j==0?0:j==1?0x80:j==2?0xf0:j==3?0x8880:(u16)rnd();const u8*table=j==5?NULL:q;size_t len=j==6?131071:sizeof q;int black=j==7;
  a[0]=b[0]=0xdeadbeef;a[n+1]=b[n+1]=0x17badc00;
  old(s+1,a+1,n,m,table,len,black);avp_gameplay_fade_serial_r750(s+1,b+1,n,m,table,len,black);assert(!memcmp(a,b,(n+2)*4));
  for(size_t i=0;i<n;i++)assert(b[i+1]==(black?0:avp_jaguar_rmw_xrgb8888(s[i+1],m,table,len)));
  assert(a[0]==0xdeadbeef&&a[n+1]==0x17badc00&&b[0]==0xdeadbeef&&b[n+1]==0x17badc00);cases++;words+=n+2;
 }assert(!memcmp(s,saved,(max+2)*4));}
 AvpR577Clut map;avp_r577_clut_init(&map,0xf0);assert(!avp_gameplay_fade_lut_r753(65535,&map));u32*lut=avp_gameplay_fade_lut_r753(65536,&map);
 #if defined(__SSE2__) && defined(__x86_64__) && !defined(AVP_FADE_R752_FORCE_SCALAR)
 assert(lut);
 #else
 assert(!lut);
 #endif

 #if defined(__SSE2__) && defined(__x86_64__) && !defined(AVP_FADE_R752_FORCE_SCALAR)
 /* Every possible mask of two colors, plus alpha-only differences. */
 for(unsigned mask=0;mask<256;mask++){
     for(unsigned k=0;k<8;k++)s[k]=((mask&(1u<<k))?0x123456u:0xabcdefu)|(rnd()&0xff000000u);
     avp_fade_rgb8_r752(s,a,q,lut);
     for(unsigned k=0;k<8;k++)assert(a[k]==avp_jaguar_rmw_xrgb8888(s[k],0xf0,q,sizeof q));
 }
 puts("PASS all 256 two-color SIMD masks with independent alpha");
 #endif
 free(lut);puts("PASS threshold and portable cutoff");printf("PASS %u differential cases, %llu output/guard words, authoritative adapter parity and immutable source\n",cases,words);
 }free(s);free(a);free(b);free(saved);return 0;}
