#include "../static_world_restore_r617.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static volatile uint64_t sink;
static void consume(const uint32_t *p,size_t n){uint64_t s=0;for(size_t i=0;i<n;i+=16)s+=p[i];sink=s;}
int main(int argc,char **argv){(void)argv;
 const unsigned dims[][2]={{17,29},{1280,720},{1919,1080},{1920,1080},{1921,1081},{2559,1439},{2560,1440},{2561,1441}};
 uint64_t checks=0;
 for(unsigned j=0;j<sizeof dims/sizeof *dims;j++){
  unsigned w=dims[j][0],h=dims[j][1];size_t n=(size_t)w*h;
  AvpStaticWorldReuse *c=calloc(1,sizeof *c);assert(c);c->key.width=w;c->key.height=h;c->valid=1;
  c->capacity=n;c->pixels=malloc(n*4);uint32_t *a=malloc((n+2)*4),*b=malloc((n+2)*4);assert(c->pixels&&a&&b);
  for(size_t i=0;i<n;i++)c->pixels[i]=(uint32_t)(i*2654435761u)^0x12345678u;
  for(unsigned black=0;black<2;black++){
   c->rgb_black=(int)black;
   for(unsigned test=0;test<6;test++){
    c->valid=test!=1;c->capacity=test==2?n-1:n;
    uint32_t *save=c->pixels;if(test==3)c->pixels=NULL;
    memset(a,0x91,(n+2)*4);memset(b,0x91,(n+2)*4);
    size_t count=test==4?n-1:n;
    uint16_t word=0;unsigned char valid=0;
    int r0=avp_static_world_restore(c,a+1,count,test==5?&word:NULL,&valid);
    int r1=avp_static_world_restore_parallel_r617(c,b+1,count,test==5?&word:NULL,&valid);
    assert(r0==r1&&!memcmp(a,b,(n+2)*4));checks+=n+2;c->pixels=save;
   }
   c->valid=1;c->capacity=n;
   if(argc>1&&w>=1920&&w<=2560&&h>=1080&&h<=1440){
    for(unsigned read=0;read<2;read++){
     double best[2]={1e9,1e9};
     for(unsigned k=0;k<12;k++)for(unsigned t=0;t<2;t++){
      unsigned m=(k+t)&1u;memset(b,0xa5,(n+2)*4);double st=now();
      assert(m?avp_static_world_restore_parallel_r617(c,b+1,n,NULL,NULL):avp_static_world_restore(c,b+1,n,NULL,NULL));
      if(read)consume(b+1,n);double ms=(now()-st)*1000;
      if(k>=2&&ms<best[m])best[m]=ms;
     }
     printf("%ux%u black=%u read=%u serial %.3f parallel %.3f speedup %.3fx\n",w,h,black,read,best[0],best[1],best[0]/best[1]);
    }
   }
  }
  /* Native plane validation and restoration remain serial. */
  c->valid=1;c->native_mode=1;c->rgb_black=0;c->native_capacity=n;
  c->native_words=malloc(n*2);c->native_valid=malloc((n+7)/8);uint16_t *wa=malloc(n*2),*wb=malloc(n*2);unsigned char *va=malloc((n+7)/8),*vb=malloc((n+7)/8);assert(c->native_words&&c->native_valid&&wa&&wb&&va&&vb);
  memset(c->native_words,0x32,n*2);memset(c->native_valid,0x5a,(n+7)/8);
  assert(avp_static_world_restore(c,a+1,n,wa,va));assert(avp_static_world_restore_parallel_r617(c,b+1,n,wb,vb));
  assert(!memcmp(a+1,b+1,n*4)&&!memcmp(wa,wb,n*2)&&!memcmp(va,vb,(n+7)/8));checks+=n;
  free(wa);free(wb);free(va);free(vb);free(a);free(b);avp_static_world_destroy(c);
 }
 printf("PASS %llu RGB entries including guards and rejected calls, native words and validity identical\n",(unsigned long long)checks);return 0;
}
