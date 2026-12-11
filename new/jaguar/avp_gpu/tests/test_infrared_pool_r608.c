#define _GNU_SOURCE
#include "../software_renderer.c"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static u32 rng=588;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void fill(u32 *m,u32 *src,float *d,size_t n,unsigned p){
    const float edge[]={0,-1,NAN,INFINITY,-INFINITY,FLT_MAX,FLT_MAX*.5f,FLT_MIN,1,5,0.99999994f,1.00000012f,4.9999995f,5.0000005f};
    for(size_t k=0;k<n;k++){
        src[k]=rnd(); m[k]=p==4?((k/128u)&1u):p==5?1u:p==6?((rnd()>>31)?(rnd()|1u):0u):0u;
        d[k]=p==0?FLT_MAX:p==1?0.5f:p==2?8.0f:p==3?1.0f+(float)(rnd()>>8)*(4.0f/16777216.0f):k%3==0?edge[(k/3)% (sizeof edge/sizeof edge[0])]:1.0f+(float)(rnd()>>8)*(4.0f/16777216.0f);
    }
}
int main(void){
    const size_t n=2560u*1440u;u32 *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4),*m=malloc(n*4);float *d=malloc(n*sizeof *d);assert(src&&a&&b&&m&&d);
    unsigned long long checks=0;
    const unsigned dims[][2]={{1919,1081},{1,1},{319,64},{320,63},{320,64},{321,65},{320,228},{853,607},{1280,720},{1920,1080},{2560,1440}};
    for(unsigned j=0;j<sizeof dims/sizeof dims[0];j++)for(unsigned p=0;p<7;p++)for(int mode=-1;mode<=5;mode++){
        unsigned w=dims[j][0],h=dims[j][1];size_t z=(size_t)w*h;fill(m,src,d,z,p);memcpy(a,src,z*4);memcpy(b,src,z*4);
        const float *depth=p==0&&mode==0?NULL:d;
        avp_predator_background_composite_full(a,m,depth,w,h,3,mode);avp_infrared_full_dispatch_r607(b,m,depth,w,h,mode);
        assert(!memcmp(a,b,z*4));checks+=z;
    }
    for(unsigned j=0;j<16;j++){
        unsigned w=1024,h=256;size_t z=(size_t)w*h;
        for(size_t k=0;k<z;k++){src[k]=(u32)(k/w)*0x010101u;m[k]=0;d[k]=1.0f+4.0f*(float)(j*w+k%w)/16383.0f;}
        memcpy(a,src,z*4);memcpy(b,src,z*4);avp_predator_background_composite_full(a,m,d,w,h,3,0);avp_infrared_full_dispatch_r607(b,m,d,w,h,0);assert(!memcmp(a,b,z*4));checks+=z;
    }
    /* Large, uneven worker partition and 4K coverage; the main fixture is
     * limited to 1440p, so allocate the large buffers separately. */
    {
        unsigned w=3840,h=2160;size_t z=(size_t)w*h;
        u32 *aa=malloc(z*4),*bb=malloc(z*4),*mm=malloc(z*4);float *dd=malloc(z*sizeof *dd);
        assert(aa&&bb&&mm&&dd);
        for(unsigned p=0;p<7;p++){
            fill(mm,aa,dd,z,p);memcpy(bb,aa,z*4);
            avp_predator_background_composite_full(aa,mm,dd,w,h,3,4);
            avp_infrared_full_dispatch_r607(bb,mm,dd,w,h,4);
            assert(!memcmp(aa,bb,z*4));checks+=z;
        }
        free(aa);free(bb);free(mm);free(dd);
    }
    u32 pixel=0xa5123456u,mask=0;avp_predator_infrared_full_r588(&pixel,NULL,NULL,1,1,0);assert(pixel==0xa5123456u);avp_predator_infrared_full_r588(NULL,&mask,NULL,1,1,0);
    printf("PASS %llu exact pixel comparisons; worker count %u\n",checks,(avp_raster_pool_key_valid && pthread_getspecific(avp_raster_pool_key)) ? ((AvpRasterPool*)pthread_getspecific(avp_raster_pool_key))->worker_count : 0u);fflush(stdout);
    if(!getenv("NO_BENCH"))for(unsigned p=0;p<7;p++){
        fill(m,src,d,n,p);double best[2]={1e9,1e9};
        for(unsigned j=0;j<6;j++)for(unsigned q=0;q<2;q++){unsigned opt=q^(j&1);memcpy(a,src,n*4);double t=now();
            if(opt)avp_infrared_full_dispatch_r607(a,m,d,2560,1440,0);else {AvpInfraredPassR607 pass={.scene=a,.mask=m,.wall_depth=d,.width=2560,.height=1440,.draw_distance_mode=0};avp_predator_infrared_prepare_r607(&pass);avp_raster_spans(avp_predator_infrared_rows_r607,&pass,1440,(unsigned)n); }
            double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("pattern=%u R607-pool=%.3f ms R608-pool=%.3f ms speedup=%.3fx\n",p,best[0],best[1],best[0]/best[1]);
    }
    free(src);free(a);free(b);free(m);free(d);return 0;
}
