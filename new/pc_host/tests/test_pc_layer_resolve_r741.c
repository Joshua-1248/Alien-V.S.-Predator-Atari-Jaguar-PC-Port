/* R741: additional span-invariant corner cases against the independent replay. */
#define main r716_main
#include "test_pc_layer_resolve_r716.c"
#undef main
static uint32_t rndstate=0x47fbb21u;
static unsigned rnd741(void){rndstate^=rndstate<<13;rndstate^=rndstate>>17;rndstate^=rndstate<<5;return rndstate;}
int main(void){
    unsigned checks=0;
    for(unsigned i=0;i<1600;i++){
        unsigned w=1+rnd741()%95,h=2+rnd741()%81;
        AvpVkLayeredFrame f;setup(&f,w,h,rnd741()%17);
        unsigned y0=rnd741()%h,y1=y0+1+rnd741()%(h-y0);
        for(unsigned k=0;k<f.layers.span_count;k++){
            AvpVkWallLayerSpan *s=&f.layers.spans[k];
            /* Mix encoding and shade endpoints with clipped / empty spans. */
            s->source_slot=rnd741()%2;s->source_x=rnd741()%31;
            s->cry_shade=(int)(rnd741()%511)-255;
        }
        compare(&f,y0,y1,1);checks++;
        /* Poison an entirely off-band span; neither resolver may inspect it. */
        AvpVkWallLayerSpan *s=&f.layers.spans[0];
        s->top=y1;s->bottom=y1;s->source_slot=UINT32_MAX;s->source_x=UINT32_MAX;s->cry_shade=INT32_MIN;
        compare(&f,y0,y1,1);checks++;
        /* Now make the same poisoned span visible: rejection mandatory. */
        s->top=y0;s->bottom=y0+1;s->row_offset=0;
        compare(&f,y0,y1,0);checks++;
        cleanup(&f);
    }
    printf("PASS %u randomized span checks (clipped, mixed, invalid)\n",checks);
    return 0;
}
