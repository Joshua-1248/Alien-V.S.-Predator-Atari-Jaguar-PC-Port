#define main r557_regression_main
#include "test_native_live_r557.c"
#undef main
#include <pthread.h>
#include <stdatomic.h>
typedef struct Fixture { AvpJaguarFramebuffer *fb; int columns; atomic_uint worker_calls; pthread_t owner; } Fixture;
static void probe(void *arg,unsigned first,unsigned last){
    Fixture *f=arg;AvpNativeCrySurface *s=r557_for(f->fb);assert(s);
    if(!pthread_equal(pthread_self(),f->owner))atomic_fetch_add(&f->worker_calls,1);
    const unsigned w=f->fb->width,h=f->fb->height;
    for(unsigned y=f->columns?0:first;y<(f->columns?h:last);y++)
      for(unsigned x=f->columns?first:0;x<(f->columns?last:w);x++){
        size_t i=(size_t)y*w+x;u16 word=(u16)(i*171u);
        if((x+y)%3u==0)avp_native_cry_store_rgb(s,i,0xabcdefu);
        else avp_r557_store(s,i,word,k_cry_rgb);
      }
}
static void dispatch(unsigned w,unsigned h,int columns){
    size_t n=(size_t)w*h,bytes=(n+7)/8;
    u32 *rgb1=calloc(n,4),*rgb2=calloc(n,4);u16 *words1=calloc(n,2),*words2=calloc(n,2);
    u8 *v1=calloc(bytes,1),*v2=calloc(bytes,1);assert(rgb1&&rgb2&&words1&&words2&&v1&&v2);
    AvpNativeCrySurface a={rgb1,words1,v1,n},b={rgb2,words2,v2,n};
    AvpJaguarFramebuffer fb={w,h,rgb1},other={w,h,rgb2};
    Fixture f={&fb,columns,ATOMIC_VAR_INIT(0),pthread_self()};
    Fixture g={&other,columns,ATOMIC_VAR_INIT(0),pthread_self()};
    for(unsigned k=0;k<4;k++){
      memset(v1,k%2?255:0,bytes);memcpy(v2,v1,bytes);
      r557_surface=&a;probe(&f,0,columns?w:h);
      r557_surface=&b;avp_native_raster_spans(probe,&g,&other,columns);assert(r557_surface==&b);
      assert(!memcmp(rgb1,rgb2,n*4));assert(!memcmp(words1,words2,n*2));assert(!memcmp(v1,v2,bytes));
    }
    if(w&7u)assert(!atomic_load(&g.worker_calls));
    else if(w*h>=640u*480u&&sysconf(_SC_NPROCESSORS_ONLN)>1)assert(atomic_load(&g.worker_calls)>0);
    printf("PASS %ux%u %s: %zu pixel checks; non-owner worker calls=%u\n",w,h,columns?"columns":"rows",4*n,atomic_load(&g.worker_calls));
    r557_surface=NULL;free(rgb1);free(rgb2);free(words1);free(words2);free(v1);free(v2);
}
typedef struct WallFixture { AvpJaguarFramebuffer *fb; AvpMaze2Occlusion occ; AvpGpuRgbImage *tex; } WallFixture;
static void r559_wall_fixture(void *arg,unsigned first,unsigned last){
    WallFixture *f=arg;const unsigned h=f->fb->height;
    PcRayHit hit={0};hit.clip_hi=(int)h;hit.d=1;
    for(unsigned x=first;x<last;x++){
        int base=(int)(x%17),height=(int)(h-x%43u-20u);
        draw_wall_seg_shift(&state,f->fb,&hit,x,base,base+height,base,height,f->tex,(int)(x%128u),5,-13,&f->occ,1.0f);
    }
}
static void production_dispatch(unsigned w,unsigned h){
    size_t n=(size_t)w*h,bytes=(n+7)/8;
    u32 *rgb1=calloc(n,4),*rgb2=calloc(n,4);u16 *words1=calloc(n,2),*words2=calloc(n,2);
    u8 *v1=calloc(bytes,1),*v2=calloc(bytes,1);float *d1=malloc(n*4),*d2=malloc(n*4);
    assert(rgb1&&rgb2&&words1&&words2&&v1&&v2&&d1&&d2);
    AvpNativeCrySurface a={rgb1,words1,v1,n},b={rgb2,words2,v2,n};
    AvpJaguarFramebuffer f1={w,h,rgb1},f2={w,h,rgb2};
    AvpGpuRgbImage tex={128,128,texrgb,texture,NULL};
    AvpFloorPass pass={0};pass.state=&state;pass.maze=maze;pass.mw=16;pass.mh=16;
    pass.px=pass.py=8.5;pass.fx=1;pass.ry=1;pass.focal=w*.5;pass.flat_tex[0]=&tex;
    for(unsigned rot=0;rot<4;rot++){
        pass.flat_rotation[0]=rot;pass.fb=&f1;r557_surface=&a;avp_floor_rows(&pass,0,h);
        pass.fb=&f2;r557_surface=&b;avp_native_raster_spans(avp_floor_rows,&pass,&f2,0);
        assert(!memcmp(rgb1,rgb2,n*4));assert(!memcmp(words1,words2,n*2));assert(!memcmp(v1,v2,bytes));
    }
    for(size_t i=0;i<n;i++)d1[i]=d2[i]=(i%7u==0)?0.5f:1000.0f;
    WallFixture wf={.fb=&f1,.occ={.width=w,.height=h,.depth=d1},.tex=&tex};
    r557_surface=&a;r559_wall_fixture(&wf,0,w);
    wf.fb=&f2;wf.occ.depth=d2;r557_surface=&b;avp_native_raster_spans(r559_wall_fixture,&wf,&f2,1);
    assert(!memcmp(rgb1,rgb2,n*4));assert(!memcmp(words1,words2,n*2));assert(!memcmp(v1,v2,bytes));assert(!memcmp(d1,d2,n*4));
    printf("PASS %ux%u production floor/column serial vs parallel: %zu pixel checks (four rotations + wall/depth)\n",w,h,n*5);
    r557_surface=NULL;free(rgb1);free(rgb2);free(words1);free(words2);free(v1);free(v2);free(d1);free(d2);
}
int main(void){
    r557_regression_main();
    AvpJaguarFramebuffer f={320,228,pixels};
    assert(!avp_r559_native_requested(NULL,&state,&f));assert(avp_r559_native_requested("auto",&state,&f));assert(!avp_r559_native_requested("0",&state,&f));
    state.host_game_micro_optimization=1;assert(!avp_r559_native_requested("auto",&state,&f));assert(avp_r559_native_requested("1",&state,&f));state.host_game_micro_optimization=0;
    f.width=1920;f.height=1080;assert(!avp_r559_native_requested("auto",&state,&f));assert(avp_r559_native_requested("1",&state,&f));
    printf("PASS unchanged default, conservative auto opt-in and explicit override policy\n");
    dispatch(320,228,0);dispatch(320,228,1);dispatch(1920,1080,0);dispatch(1920,1080,1);dispatch(2560,1440,0);dispatch(2560,1440,1);dispatch(853,607,0);dispatch(853,607,1);production_dispatch(1920,1080);production_dispatch(2560,1440);return 0;
}
