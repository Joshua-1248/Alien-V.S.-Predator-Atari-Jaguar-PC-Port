#define main r557_test_main
#include "test_native_live_r557.c"
#undef main
/* Compare real production dispatch with micro optimization on/off, including
 * native validity and RGB output, serial vs parallel worker partition. */
int main(void){
    r557_test_main();
    const unsigned sizes[][2]={{320,228},{853,607},{1920,1080},{2560,1440}};
    for(unsigned k=0;k<4;k++){
        unsigned w=sizes[k][0],h=sizes[k][1];size_t n=(size_t)w*h,nb=(n+7)/8;
        u32 *r1=calloc(n,4),*r2=calloc(n,4);u16 *w1=calloc(n,2),*w2=calloc(n,2);u8 *v1=malloc(nb),*v2=malloc(nb);
        assert(r1&&r2&&w1&&w2&&v1&&v2);
        AvpNativeCrySurface a={r1,w1,v1,n},b={r2,w2,v2,n};AvpJaguarFramebuffer f1={w,h,r1},f2={w,h,r2};
        AvpGpuRgbImage tex={128,128,texrgb,texture,NULL};AvpFloorPass p={0};p.state=&state;p.maze=maze;p.mw=16;p.mh=16;p.px=8.5;p.py=8.5;p.focal=w*.5;p.flat_tex[0]=&tex;
        for(unsigned rot=0;rot<4;rot++){
            p.flat_rotation[0]=rot;p.fx=rot&1?.6:1;p.fy=rot&1?.8:0;p.rx=-p.fy;p.ry=p.fx;
            memset(v1,0x5a,nb);memset(v2,0x5a,nb);
            p.fb=&f1;r557_surface=&a;state.host_game_micro_optimization=0;avp_floor_rows(&p,0,h);
            p.fb=&f2;r557_surface=&b;state.host_game_micro_optimization=1;avp_native_raster_spans(avp_floor_rows,&p,&f2,0);
            assert(!memcmp(r1,r2,n*4));assert(!memcmp(w1,w2,n*2));assert(!memcmp(v1,v2,nb));
        }
        printf("PASS production micro-off vs micro-on, %ux%u: %zu RGB/CRY/validity checks\n",w,h,4*n);
        r557_surface=NULL;free(r1);free(r2);free(w1);free(w2);free(v1);free(v2);
    }
    return 0;
}
