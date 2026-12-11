#define _POSIX_C_SOURCE 200809L
#include "../frame_copy_fast.h"
#include "../frame_copy_policy_r621.h"
#include "../scanline_fast.h"
#include "pc/pc_vignette.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.0+t.tv_nsec/1e6;}
static void post(AvpPcVignetteMask *mask,uint32_t *dst,unsigned w,unsigned h,unsigned mode){
 if(mode==0||mode==13)avp_pc_vignette_apply_dispatch_r615(mask,dst,w,w,h,0,0,w,h,50,avp_vignette_dispatch_r615);
 if(mode>=1){AvpPcScanlines s={1,mode==13?AVP_SCAN_DIAGONAL_GRID:mode-1,3,4,65,5};avp_micro_scanline_parallel_r614(&s,dst,w,w,h);}}
int main(void){
 AvpPcScanlines s={1,AVP_SCAN_DIAGONAL_GRID,3,4,65,5};
 assert(avp_frame_copy_cached_eligible_r621(2560,1440,0,0,0,&s));
 assert(!avp_frame_copy_cached_eligible_r621(3840,2160,0,0,0,&s));
 assert(!avp_frame_copy_cached_eligible_r621(2560,1440,1,0,0,&s));
 assert(!avp_frame_copy_cached_eligible_r621(2560,1440,0,1,0,&s));
 s.thickness=1;s.spacing=15;assert(!avp_frame_copy_cached_eligible_r621(2560,1440,0,0,0,&s));
 s.enabled=0;assert(!avp_frame_copy_cached_eligible_r621(2560,1440,0,0,0,&s));
 assert(avp_frame_copy_cached_eligible_r621(2560,1440,0,0,1,&s));
unsigned dims[][2]={{1920,1080},{2560,1440},{2561,1441},{3440,1440},{3840,2160}};uint64_t checks=0;for(unsigned k=1;k<2;k++){unsigned w=dims[k][0],h=dims[k][1];size_t n=(size_t)w*h;uint32_t *a=malloc((n+2)*4),*b=malloc((n+2)*4),*ref=malloc((n+2)*4);assert(a&&b&&ref);for(size_t i=0;i<n+2;i++)a[i]=(uint32_t)i*0x9e3779b9u+0x01234567;AvpPcVignetteMask mask={0};AvpMicroFrameCopy p={a+1,b+1,w};for(unsigned mode=0;mode<14;mode++){memcpy(ref,a,(n+2)*4);post(&mask,ref+1,w,h,mode);double best[2]={1e9,1e9};for(unsigned r=0;r<7;r++)for(unsigned j=0;j<2;j++){unsigned t=(r+j)%2;b[0]=a[0];b[n+1]=a[n+1];double st=now();if(t)avp_micro_frame_copy_cached_r621(p.src,p.dst,w,h);else avp_micro_frame_copy_parallel(p.src,p.dst,w,h);post(&mask,p.dst,w,h,mode);double ms=now()-st;if(r>=2&&ms<best[t])best[t]=ms;assert(!memcmp(b,ref,(n+2)*4));checks+=n+2;}printf("%ux%u mode%u stream %.3f temporal %.3f speedup %.3f\n",w,h,mode,best[0],best[1],best[0]/best[1]);}avp_pc_vignette_destroy(&mask);free(a);free(b);free(ref);}printf("PASS %llu words\n",(unsigned long long)checks);}
