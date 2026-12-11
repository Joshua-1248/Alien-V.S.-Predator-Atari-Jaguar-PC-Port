#define _GNU_SOURCE
#include "../software_renderer.c"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static u32 rng=590;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void fill(u32 *m,u32 *src,float *d,size_t n,unsigned p){
    const float edge[]={0,-1,NAN,INFINITY,-INFINITY,FLT_MAX,FLT_MAX*.5f,FLT_MIN,1,5,0.99999994f,1.00000012f,4.9999995f,5.0000005f};
    for(size_t k=0;k<n;k++){
        src[k]=rnd(); m[k]=p==4?((k/128u)&1u):p==5?1u:p==6?((rnd()>>31)?(rnd()|1u):0u):0u;
        d[k]=p==0?FLT_MAX:p==1?0.5f:p==2?8.0f:p==3?1.0f+(float)(rnd()>>8)*(4.0f/16777216.0f):k%3==0?edge[(k/3)% (sizeof edge/sizeof edge[0])]:1.0f+(float)(rnd()>>8)*(4.0f/16777216.0f);
    }
}
int main(void){
    const size_t n=3840u*2160u;u32 *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4),*m=malloc(n*4);float *d=malloc(n*sizeof *d);assert(src&&a&&b&&m&&d);
    unsigned long long checks=0;
    const unsigned dims[][2]={{1,1},{2,73},{319,64},{320,63},{320,64},{321,65},{320,228},{853,607},{1023,511},{1280,720},{1920,1080},{2560,1440},{1280,65},{1920,65},{3840,65},{2560,1441},{3840,2160}};
    for(unsigned j=0;j<sizeof dims/sizeof dims[0];j++)for(unsigned p=0;p<7;p++)for(int mode=-1;mode<=5;mode++){
        unsigned w=dims[j][0],h=dims[j][1];size_t z=(size_t)w*h;fill(m,src,d,z,p);memcpy(a,src,z*4);memcpy(b,src,z*4);
        const float *depth=p==0&&mode==0?NULL:d;
        avp_predator_infrared_background_composite_depth_rgb16(a,m,depth,w,h,mode);avp_infrared_sampled_dispatch_r609(b,m,depth,w,h,mode);
        assert(!memcmp(a,b,z*4));checks+=z;
    }
    for(unsigned j=0;j<16;j++){
        unsigned w=320,h=256;size_t z=(size_t)w*h;
        for(size_t k=0;k<z;k++){src[k]=(u32)(k/w)*0x010101u;m[k]=0;d[k]=1.0f+4.0f*(float)((j*w+k%w)%16384u)/16383.0f;}
        memcpy(a,src,z*4);memcpy(b,src,z*4);avp_predator_infrared_background_composite_depth_rgb16(a,m,d,w,h,0);avp_infrared_sampled_dispatch_r609(b,m,d,w,h,0);assert(!memcmp(a,b,z*4));checks+=z;
    }
    u32 pixel=0xa5123456u,mask=0;avp_predator_infrared_fixed_r596(&pixel,NULL,NULL,1,1,0);assert(pixel==0xa5123456u);avp_predator_infrared_fixed_r596(NULL,&mask,NULL,1,1,0);
    printf("PASS %llu exact pixel comparisons\n",checks);fflush(stdout);
    if(!getenv("NO_BENCH"))for(unsigned res=0;res<2;res++)for(unsigned p=0;p<7;p++){
        const unsigned w=res?3840:2560,h=res?2160:1440;const size_t n=(size_t)w*h;
        fill(m,src,d,n,p);double best[2]={1e9,1e9};
        for(unsigned j=0;j<6;j++)for(unsigned q=0;q<2;q++){unsigned opt=q^(j&1);memcpy(a,src,n*4);double t=now();
            if(opt)avp_infrared_sampled_dispatch_r609(a,m,d,w,h,0);else avp_predator_infrared_fixed_r596(a,m,d,w,h,0);
            double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("width=%u pattern=%u R608=%.3f ms R609=%.3f ms speedup=%.3fx\n",w,p,best[0],best[1],best[0]/best[1]);
    }
    free(src);free(a);free(b);free(m);free(d);return 0;
}
