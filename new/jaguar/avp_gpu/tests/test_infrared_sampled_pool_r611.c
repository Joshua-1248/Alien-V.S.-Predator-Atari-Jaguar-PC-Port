#define _GNU_SOURCE
#include "../software_renderer.c"
#include "../thermal_vision.c"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static u32 rng=590;static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void fill(u32 *m,u32 *src,float *d,size_t n,unsigned p,unsigned width){
    const float edge[]={0,-1,NAN,INFINITY,-INFINITY,FLT_MAX,FLT_MAX*.5f,FLT_MIN,1,5,0.99999994f,1.00000012f,4.9999995f,5.0000005f};
    for(size_t k=0;k<n;k++){
        src[k]=rnd(); m[k]=p==4?((k/128u)&1u):p==5?1u:p==6?((rnd()>>31)?(rnd()|1u):0u):p==8?((k/128u)&1u):0u;
        d[k]=p==0?FLT_MAX:p==1?0.5f:p==2?8.0f:p==3?1.0f+(float)(rnd()>>8)*(4.0f/16777216.0f):k%3==0?edge[(k/3)% (sizeof edge/sizeof edge[0])]:1.0f+(float)(rnd()>>8)*(4.0f/16777216.0f);
        if(p>=7){
            const unsigned col=(unsigned)(k%width),row=(unsigned)(k/width);
            d[k]=1.01f+3.98f*(float)((col*73u+(row/64u)*41u)%1024u)/1023.0f;
            if(p==9&&row%17u==3u)d[k]=edge[col%(sizeof edge/sizeof edge[0])];
        }
    }
}
int main(void){
    const size_t n=3840u*2160u;u32 *src=malloc(n*4),*a=malloc(n*4),*b=malloc(n*4),*m=malloc(n*4);float *d=malloc(n*sizeof *d);assert(src&&a&&b&&m&&d);
    unsigned long long checks=0;
    const unsigned dims[][2]={{320,65},{1280,720},{2560,1440},{2560,1441},{3840,2160}};
    for(unsigned j=0;j<sizeof dims/sizeof dims[0];j++)for(unsigned p=0;p<10;p++)for(int mode=0;mode<5;mode++){
        unsigned w=dims[j][0],h=dims[j][1];size_t z=(size_t)w*h;fill(m,src,d,z,p,w);memcpy(a,src,z*4);memcpy(b,src,z*4);
        const float *depth=p==0&&mode==0?NULL:d;
        avp_predator_infrared_background_composite_depth_rgb16(a,m,depth,w,h,mode);avp_infrared_sampled_dispatch_r609(b,m,depth,w,h,mode);
        assert(!memcmp(a,b,z*4));checks+=z;
    }
    /* Explicitly exercise the selector, then exact cache hits/misses, interrupted
     * depths, masks, uneven partitions and the single-row fallback. */
    for(unsigned w=2560;w<=3840;w+=1280){
        const unsigned h=67;size_t z=(size_t)w*h;
        fill(m,src,d,z,9,w);memcpy(a,src,z*4);memcpy(b,src,z*4);
        AvpInfraredPassR607 pass={.scene=b,.mask=m,.wall_depth=d,.width=w,.height=h,.draw_distance_mode=0};
        avp_predator_infrared_prepare_r607(&pass);
        assert(infrared_sampled_coherent_r610(&pass,0,2));
        assert(!infrared_sampled_coherent_r610(&pass,0,1));
        avp_predator_infrared_background_composite_depth_rgb16(a,m,d,w,h,0);
        avp_predator_infrared_sampled_rows_r611(&pass,0,1);
        avp_predator_infrared_sampled_rows_r611(&pass,1,33);
        avp_predator_infrared_sampled_rows_r611(&pass,33,h);
        assert(!memcmp(a,b,z*4));checks+=z;
        const unsigned step=w/320u;
        for(unsigned i=0;i<320u;i+=4u)d[w+i*step+step/2u]=8.0f;
        assert(!infrared_sampled_coherent_r610(&pass,0,2));
    }
    /* Directly exercise the fallback and selection across all row-depth modes,
     * including arbitrary IEEE float encodings and exact endpoint neighbors. */
    for(unsigned w=2560;w<=3840;w+=1280)for(int mode=-1;mode<=5;mode++)for(unsigned present=0;present<2;present++){
        const unsigned h=73;const size_t z=(size_t)w*h;
        fill(m,src,d,z,6,w);
        for(size_t k=0;k<z;k+=3){u32 bits=rnd();memcpy(d+k,&bits,sizeof bits);}
        memcpy(a,src,z*4);memcpy(b,src,z*4);
        const float *depth=present?d:NULL;
        AvpInfraredPassR607 pass={.scene=b,.mask=m,.wall_depth=depth,.width=w,.height=h,.draw_distance_mode=mode};
        avp_predator_infrared_prepare_r607(&pass);
        avp_predator_infrared_background_composite_depth_rgb16(a,m,depth,w,h,mode);
        avp_predator_infrared_sampled_rows_r611(&pass,0,1);
        avp_predator_infrared_sampled_rows_r611(&pass,1,39);
        avp_predator_infrared_sampled_rows_r611(&pass,39,h);
        assert(!memcmp(a,b,z*4));checks+=z;
    }
    /* Ensure selector priority and conservative fallback. */
    {
        const unsigned w=2560,h=67;const size_t z=(size_t)w*h;
        AvpInfraredPassR607 pass={.scene=b,.mask=m,.wall_depth=d,.width=w,.height=h,.draw_distance_mode=0};
        fill(m,src,d,z,1,w);assert(infrared_sampled_select_r611(&pass,0,2)==2u);
        fill(m,src,d,z,2,w);assert(infrared_sampled_select_r611(&pass,0,2)==2u);
        fill(m,src,d,z,0,w);assert(infrared_sampled_select_r611(&pass,0,2)==0u);
        fill(m,src,d,z,3,w);assert(infrared_sampled_select_r611(&pass,0,2)==0u);
        fill(m,src,d,z,7,w);assert(infrared_sampled_select_r611(&pass,0,2)==1u);
        assert(infrared_sampled_select_r611(&pass,0,1)==0u);
        pass.wall_depth=NULL;assert(infrared_sampled_select_r611(&pass,0,2)==0u);
        /* Force selection despite subsequent random, nonfinite and invalid
         * depths; the classifier must not assume later rows are endpoints. */
        fill(m,src,d,z,6,w);
        for(unsigned k=0;k<2u*w;k++)d[k]=(k&1u)?0.5f:8.0f;
        for(size_t k=2u*w;k<z;k+=3){u32 bits=rnd();memcpy(d+k,&bits,sizeof bits);}
        pass.wall_depth=d;assert(infrared_sampled_select_r611(&pass,0,h)==2u);
        memcpy(a,src,z*4);memcpy(b,src,z*4);
        avp_predator_infrared_prepare_r607(&pass);
        avp_predator_infrared_background_composite_depth_rgb16(a,m,d,w,h,0);
        avp_predator_infrared_sampled_rows_r611(&pass,0,h);
        assert(!memcmp(a,b,z*4));checks+=z;
    }
    for(unsigned j=0;j<16;j++){
        unsigned w=320,h=256;size_t z=(size_t)w*h;
        for(size_t k=0;k<z;k++){src[k]=(u32)(k/w)*0x010101u;m[k]=0;d[k]=1.0f+4.0f*(float)((j*w+k%w)%16384u)/16383.0f;}
        memcpy(a,src,z*4);memcpy(b,src,z*4);avp_predator_infrared_background_composite_depth_rgb16(a,m,d,w,h,0);avp_infrared_sampled_dispatch_r609(b,m,d,w,h,0);assert(!memcmp(a,b,z*4));checks+=z;
    }
    u32 pixel=0xa5123456u,mask=0;avp_predator_infrared_fixed_r596(&pixel,NULL,NULL,1,1,0);assert(pixel==0xa5123456u);avp_predator_infrared_fixed_r596(NULL,&mask,NULL,1,1,0);
    printf("PASS %llu exact pixel comparisons\n",checks);fflush(stdout);
    if(!getenv("NO_BENCH"))for(unsigned res=0;res<2;res++)for(unsigned p=0;p<11;p++){
        const unsigned w=res?3840:2560,h=res?2160:1440;const size_t n=(size_t)w*h;
        fill(m,src,d,n,p==10?0:p,w);const float *depth=p==10?NULL:d;double best[2]={1e9,1e9};
        for(unsigned j=0;j<6;j++)for(unsigned q=0;q<2;q++){unsigned opt=q^(j&1);memcpy(a,src,n*4);double t=now();
            if(opt)avp_infrared_sampled_dispatch_r609(a,m,depth,w,h,0);else { AvpInfraredPassR607 pass={.scene=a,.mask=m,.wall_depth=depth,.width=w,.height=h,.draw_distance_mode=0}; avp_predator_infrared_prepare_r607(&pass); avp_raster_spans(avp_predator_infrared_sampled_rows_r610,&pass,h,(unsigned)n); }
            double ms=(now()-t)*1000;if(j&&ms<best[opt])best[opt]=ms;
        }
        printf("width=%u pattern=%u R610=%.3f ms R611=%.3f ms speedup=%.3fx\n",w,p,best[0],best[1],best[0]/best[1]);
    }
    free(src);free(a);free(b);free(m);free(d);return 0;
}
