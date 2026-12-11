#include "../static_world_save_r622.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.0+t.tv_nsec/1e6;}
static size_t checked;
static void pattern_fill(uint32_t *p,size_t n,int pattern){
    if(pattern==1)p[0]=1;else if(pattern==2)p[n-1]=0x80000000;
    else if(pattern==3)for(size_t i=0;i<n;i++)p[i]=(uint32_t)(i*2654435761u);
    else if(pattern==4)p[n/2]=0x00f00f00;else if(pattern==5)p[8192<n?8192:n-1]=0x01000000;
}
static void compare(unsigned w,unsigned h,int pattern,int filter,int native,int invalid)
{
    size_t n=(size_t)w*h;
    uint32_t *p=calloc(n+2,sizeof(*p));uint16_t *words=native?malloc(n*2):NULL;
    unsigned char *valid=native?malloc((n+7)/8):NULL;
    AvpStaticWorldReuse *a=calloc(1,sizeof(*a)),*b=calloc(1,sizeof(*b));
    assert(p&&a&&b&&(!native||(words&&valid)));
    p[0]=0x11223344;p[n+1]=0x55667788;pattern_fill(p+1,n,pattern);
    if(native){for(size_t i=0;i<n;i++)words[i]=(uint16_t)i;memset(valid,0xa5,(n+7)/8);}
    a->key.width=b->key.width=w;a->key.height=b->key.height=h;
    a->observed=b->observed=invalid!=1;a->valid=b->valid=1;
    a->native_mode=b->native_mode=native;a->black_only_filter=b->black_only_filter=filter;
    size_t count=n-(invalid==2);
    for(int repeat=0;repeat<2;repeat++){
        int r=avp_static_world_save_planes(a,p+1,count,words,valid);
        int s=avp_static_world_save_parallel_r622(b,p+1,count,words,valid);
        assert(r==s&&a->valid==b->valid&&a->rgb_black==b->rgb_black&&a->black_rejected==b->black_rejected&&a->capacity==b->capacity&&a->native_capacity==b->native_capacity);
        if(r&&!a->rgb_black){assert(!memcmp(a->pixels,b->pixels,n*4));checked+=n;}
        if(r&&native){assert(!memcmp(a->native_words,b->native_words,n*2));assert(!memcmp(a->native_valid,b->native_valid,(n+7)/8));}
        assert(p[0]==0x11223344&&p[n+1]==0x55667788);
    }
    avp_static_world_destroy(a);avp_static_world_destroy(b);free(p);free(words);free(valid);
}
static void bench(unsigned w,unsigned h,int pattern,int filter)
{
    size_t n=(size_t)w*h;uint32_t *p=calloc(n,sizeof(*p));
    AvpStaticWorldReuse *a=calloc(1,sizeof(*a)),*b=calloc(1,sizeof(*b));assert(p&&a&&b);
    a->key.width=b->key.width=w;a->key.height=b->key.height=h;a->observed=b->observed=1;
    a->black_only_filter=b->black_only_filter=filter;pattern_fill(p,n,pattern);
    for(size_t i=0;i<n;i+=1024){volatile uint32_t *q=p+i;*q=*q;}
    double best[2]={1e9,1e9};
    for(int k=0;k<10;k++)for(int order=0;order<2;order++){
        int j=(k+order)&1;double t=now();int r=0;
        for(int rep=0;rep<4;rep++)r=j?avp_static_world_save_parallel_r622(b,p,n,NULL,NULL):avp_static_world_save_planes(a,p,n,NULL,NULL);
        double ms=(now()-t)/4;if(k>=2&&ms<best[j])best[j]=ms;
        assert(r==(!filter||pattern==0));
    }
    printf("%ux%u pattern=%d filter=%d serial=%.4f parallel=%.4f speedup=%.3f\n",w,h,pattern,filter,best[0],best[1],best[0]/best[1]);
    avp_static_world_destroy(a);avp_static_world_destroy(b);free(p);
}
int main(void){
    unsigned sizes[][2]={{320,228},{1919,1080},{1920,1080},{1921,1081},{2560,1440},{2561,1440}};
    for(unsigned i=0;i<sizeof(sizes)/sizeof(*sizes);i++)for(int p=0;p<6;p++)for(int f=0;f<2;f++)compare(sizes[i][0],sizes[i][1],p,f,0,0);
    for(int p=0;p<6;p++){compare(1920,1080,p,0,1,0);compare(1920,1080,p,0,0,1);compare(1920,1080,p,0,0,2);}
    printf("PASS: %zu exact cached RGB word comparisons; validity, black classification, allocation size, native planes and guards\n",checked);fflush(stdout);
    for(int i=2;i<=4;i+=2)for(int p=0;p<6;p++)for(int f=0;f<2;f++)bench(sizes[i][0],sizes[i][1],p,f);
    return 0;
}
