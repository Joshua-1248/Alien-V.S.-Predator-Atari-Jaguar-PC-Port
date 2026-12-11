/* R575 native rows are identical to current micro-off rows. Compare output
 * and immutable planes, including odd-width worker span boundaries. */
#include "../software_renderer.c"
#include <assert.h>
#include <stdio.h>
#include <time.h>
static u32 rng=94831u;
static u32 rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static double now(void){return (double)clock()/CLOCKS_PER_SEC;}
int main(void){
    static u8 q[131072];
    for(size_t i=0;i<sizeof q;i++)q[i]=(u8)(rnd()>>24);
    const unsigned sizes[][2]={{321,3},{853,607},{1920,1080},{2560,1440},{1025,19}};
    uint64_t checks=0,spans=0;
    for(unsigned k=0;k<sizeof sizes/sizeof sizes[0];k++){
        unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h,nb=(n+7)/8;
        u32 *a=malloc(n*4),*b=malloc(n*4),*src=malloc(n*4);
        u16 *words=malloc(n*2),*words_copy=malloc(n*2);u8 *valid=malloc(nb),*valid_copy=malloc(nb);
        assert(a&&b&&src&&words&&words_copy&&valid&&valid_copy);
        for(size_t i=0;i<n;i++){src[i]=rnd();words[i]=(u16)(rnd()>>8);}
        memcpy(words_copy,words,n*2);
        AvpJaguarFramebuffer fa={0},fb={0};fa.width=fb.width=w;fa.height=fb.height=h;fa.pixels=a;fb.pixels=b;
        AvpNativeCrySurface sa={0},sb={0};sa.rgb=a;sb.rgb=b;sa.words=sb.words=words;sa.valid=sb.valid=valid;sa.count=sb.count=n;
        AvpVmodePass p={0};p.q=q;p.n=sizeof q;p.full_resolution=1;
        for(unsigned pattern=0;pattern<5;pattern++){
            for(size_t i=0;i<nb;i++)valid[i]=pattern==0?255:pattern==1?0:pattern==2?(u8)(i&255u):pattern==3?(u8)(rnd()>>24):(i/128)%2?255:0;
            memcpy(valid_copy,valid,nb);
            for(unsigned m=2;m<=6;m+=4){p.mode=m;memcpy(a,src,n*4);memcpy(b,src,n*4);
                p.fb=&fa;p.micro=0;r557_surface=&sa;avp_vmode_rows(&p,0,h);
                p.fb=&fb;p.micro=1;r557_surface=&sb;
                for(unsigned y=0;y<h;){unsigned e=y+1+(rnd()%19u);if(e>h)e=h;avp_vmode_rows(&p,y,e);spans++;y=e;}
                assert(!memcmp(a,b,n*4));assert(!memcmp(words,words_copy,n*2));assert(!memcmp(valid,valid_copy,nb));checks+=n;
                if(k==3 && !getenv("NO_BENCH")){
                    double best[2]={1e9,1e9};p.fb=&fa;r557_surface=&sa;
                    for(unsigned opt=0;opt<2;opt++){p.micro=opt;for(unsigned j=0;j<5;j++){memcpy(a,src,n*4);double t=now();avp_vmode_rows(&p,0,h);double ms=(now()-t)*1000;if(ms<best[opt])best[opt]=ms;}}
                    printf("pattern=%u mode=%u baseline=%.3f ms optimized=%.3f ms speedup=%.3fx\n",pattern,m,best[0],best[1],best[0]/best[1]);
                }
            }
        }
        r557_surface=NULL;free(a);free(b);free(src);free(words);free(words_copy);free(valid);free(valid_copy);
    }
    printf("PASS %llu pixels, %llu spans; word and validity planes unchanged\n",(unsigned long long)checks,(unsigned long long)spans);return 0;
}
