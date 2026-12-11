#include "../sprite_order_r525.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define MAX 1024u
static uint32_t rng=0x52512345u;
static unsigned rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static void legacy(double *d,unsigned *o,unsigned n){
    for(unsigned i=1;i<n;i++){
        unsigned oi=o[i];double di=d[i];unsigned j=i;
        while(j&&d[j-1u]<di){d[j]=d[j-1u];o[j]=o[j-1u];--j;}
        d[j]=di;o[j]=oi;
    }
}
static void fixture(double *d,unsigned *o,unsigned n,unsigned style){
    for(unsigned i=0;i<n;i++){
        o[i]=i*3u+1u;
        switch(style){
        case 0:d[i]=(double)(rnd()%100000u)/8.0;break;
        case 1:d[i]=(double)(rnd()%13u);break;
        case 2:d[i]=(double)i;break;
        case 3:d[i]=(double)(n-i);break;
        case 4:d[i]=0.0;break;
        case 5:d[i]=(i%17u==0u)?NAN:(double)(rnd()%100u);break;
        case 6:d[i]=(i%7u==0u)?INFINITY:(double)(rnd()%100u);break;
        default:d[i]=(i%2u)?-0.0:0.0;break;
        }
    }
}
static volatile unsigned sink;
static double seconds(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (double)t.tv_sec+(double)t.tv_nsec*1e-9;}
int main(int argc,char **argv){
    double a[MAX],b[MAX],td[MAX];unsigned x[MAX],y[MAX],to[MAX];
    unsigned long long total=0;
    for(unsigned n=0;n<=MAX;n++)for(unsigned s=0;s<8;s++)for(unsigned r=0;r<3;r++){
        fixture(a,x,n,s);memcpy(b,a,n*sizeof(*a));memcpy(y,x,n*sizeof(*x));
        legacy(a,x,n);avp_sprite_order_hybrid(b,y,td,to,n);
        if(memcmp(a,b,n*sizeof(*a))||memcmp(x,y,n*sizeof(*x))){fprintf(stderr,"mismatch n=%u style=%u\n",n,s);return 1;}
        total+=n;
    }
    printf("PASS %u fixtures, %llu exact ordered keys and IDs\n",1025u*8u*3u,total);
    if(argc>1 && argv[1][0]=='b'){
        const unsigned ns[]={98,147,394,414,768,931};
        double initial[32][MAX];unsigned indices[32][MAX];
        for(unsigned z=0;z<sizeof(ns)/sizeof(ns[0]);z++){
            unsigned n=ns[z];for(unsigned r=0;r<32;r++)fixture(initial[r],indices[r],n,0);
            double t[2][7];
            for(unsigned round=0;round<7;round++)for(unsigned k=0;k<2;k++){
                unsigned mode=(round+k)%2;double start=seconds();
                for(unsigned r=0;r<2000;r++){
                    unsigned f=r%32;memcpy(a,initial[f],n*sizeof(*a));memcpy(x,indices[f],n*sizeof(*x));
                    if(mode)avp_sprite_order_hybrid(a,x,td,to,n);else legacy(a,x,n);
                    sink+=x[r%n];
                }t[mode][round]=(seconds()-start)*1e9/2000.0;
            }
            for(unsigned m=0;m<2;m++)for(unsigned i=1;i<7;i++){double v=t[m][i];unsigned j=i;while(j&&t[m][j-1]>v){t[m][j]=t[m][j-1];j--;}t[m][j]=v;}
            printf("%u actors: legacy %.1f ns hybrid %.1f ns speedup %.3fx\n",n,t[0][3],t[1][3],t[0][3]/t[1][3]);fflush(stdout);
        }
    }
    return 0;
}
