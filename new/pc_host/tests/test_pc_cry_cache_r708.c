/* R708: exercise first-use concurrency, exact CRY values, independent caller
 * ownership, invalid input and repeated conversion timings. */
#define _POSIX_C_SOURCE 200809L
#include "jaguar/avp_gpu/world_texture_transfer.h"
#include "jaguar/cry.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define N AVP_WORLD_GPU_CRY_LUT_WORDS
#define THREADS 8
static uint32_t ref[N];
static pthread_barrier_t barrier;
int avp_cry_r707_build(uint32_t *,size_t);
static void *run(void *arg){
    (void)arg;
    uint32_t *p=malloc((N+1u)*sizeof(*p));assert(p);
    p[N]=0xdecafbad;
    pthread_barrier_wait(&barrier);
    const uint32_t *shared=avp_world_gpu_shared_cry_lut_r776();assert(shared);
    for(unsigned i=0;i<64;i++){
        assert(avp_world_gpu_shared_cry_lut_r776()==shared&&!memcmp(shared,ref,sizeof(ref)));
        assert(avp_world_gpu_build_cry_lut(p,N+1u));
        assert(!memcmp(p,ref,sizeof(ref))&&p[N]==0xdecafbad);
        p[(i*1237u)%N]^=0xffffffu; /* must not contaminate shared cache */
    }
    free(p);return NULL;
}
static double now(void){struct timespec ts;assert(!clock_gettime(CLOCK_MONOTONIC,&ts));return ts.tv_sec+ts.tv_nsec*1e-9;}
static double bench(int (*fn)(uint32_t *,size_t),uint32_t *p){
    double start=now();
    for(unsigned i=0;i<1000;i++)assert(fn(p,N));
    return (now()-start)*1000.0/1000.0;
}
int main(void){
    pthread_t t[THREADS];uint32_t *p=malloc((N+1u)*sizeof(*p));assert(p);
    assert(avp_cry_r707_build(ref,N));
    for(unsigned i=0;i<N;i++){u8 r,g,b;avp_jaguar_cry16_to_rgb((u16)i,&r,&g,&b);assert(ref[i]==((uint32_t)r<<16u| (uint32_t)g<<8u|b));}
    memset(p,0x51,(N+1u)*4u);
    assert(!avp_world_gpu_build_cry_lut(NULL,N));assert(!avp_world_gpu_build_cry_lut(p,N-1));
    for(unsigned i=0;i<=N;i++)assert(p[i]==0x51515151u);
    assert(!pthread_barrier_init(&barrier,NULL,THREADS));
    for(unsigned i=0;i<THREADS;i++)assert(!pthread_create(&t[i],NULL,run,NULL));
    for(unsigned i=0;i<THREADS;i++)assert(!pthread_join(t[i],NULL));
    assert(!pthread_barrier_destroy(&barrier));
    printf("PASS: 65536 exact colors, 512 concurrent independent LUT copies and 512 canonical reads, invalid inputs and tail canaries\n");
    double a=bench(avp_cry_r707_build,p),b=bench(avp_world_gpu_build_cry_lut,p);
    assert(!memcmp(p,ref,sizeof(ref)));
    printf("R707 %.6f ms/call; R708 %.6f ms/call; speedup %.2fx (1000 warm calls each)\n",a,b,a/b);
    free(p);return 0;
}
