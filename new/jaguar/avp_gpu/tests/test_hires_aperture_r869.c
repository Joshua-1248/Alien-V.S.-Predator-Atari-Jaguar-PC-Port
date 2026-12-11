#include "../hires_aperture_r869.h"
#include <assert.h>
#include <stdio.h>
static unsigned checks;
static void check(int ok){++checks;assert(ok);}
static uint8_t *read_bytes(const char *dir,const char *name,size_t n){
    char path[1024];snprintf(path,sizeof(path),"%s/%s",dir,name);FILE *f=fopen(path,"rb");assert(f);uint8_t *p=malloc(n);assert(p);assert(fread(p,1,n,f)==n);fclose(f);return p;
}
int main(int argc,char **argv){
    const unsigned w=1254,h=1254;const size_t n=(size_t)w*h;
    uint8_t *rgb=calloc(n,3),*alpha=malloc(n);assert(rgb&&alpha);memset(alpha,255,n);
    for(unsigned x=0;x<w;x++){
        unsigned edge=x<w/2?x:w-1-x;
        if(edge<150)continue;
        unsigned top=220-edge/4,bottom=h-top;
        for(unsigned y=top;y<bottom;y++)alpha[(size_t)y*w+x]=0;
    }
    AvpHiresApertureR869 p={0};check(avp_hr_profile_r869(&p,rgb,alpha,w,h));
    for(unsigned ref=0;ref<2;ref++)for(unsigned x=0;x<w;x++){
        double tc=(x+0.5)/w;unsigned wall=4u*8u+ref*128u;
        AvpHiresLayoutR869 closed,opened;check(avp_hr_layout_r869(&p,wall,0,tc,&closed));check(!closed.visibility);
        check(avp_hr_layout_r869(&p,wall,48,tc,&opened));
        if(closed.count>=2&&opened.count>=2){
            check(closed.spans[0].top==opened.spans[0].top&&closed.spans[0].bottom==opened.spans[0].bottom&&closed.spans[0].col==opened.spans[0].col);
            check(closed.spans[1].top==opened.spans[1].top&&closed.spans[1].bottom==opened.spans[1].bottom&&closed.spans[1].col==opened.spans[1].col);
        }
        for(unsigned type=9;type<=11;type++)for(unsigned open=0;open<=100;open+=10){
            AvpHiresLayoutR869 v;check(avp_hr_layout_r869(&p,type*8u+ref*128u,open,tc,&v));
            check(v.count<=4);if(!open)check(!v.visibility);
            for(unsigned j=0;j<v.count;j++)check(v.spans[j].top>=-64&&v.spans[j].bottom<=64&&v.spans[j].top<v.spans[j].bottom);
        }
    }
    for(unsigned ref=0;ref<2;ref++)for(unsigned i=0;i<100000;i++){
        double tc=(i+0.5)/100000.0;int tx=(int)(tc*128);if(ref)tx=127-tx;
        double u=avp_gpu_hires_wall_u(tx,tc,ref,0);check(fabs(u-(ref?1.0-tc:tc))<1e-12);
        check(avp_gpu_hires_wall_x(tx,tc,ref,0,w)==(int)(u*w));
    }
    /* R872: half-wall phase must increase across every native column. */
    for(unsigned ref=0;ref<2;ref++){
        double prev=-1.0;unsigned accepted=0;
        for(unsigned i=0;i<262144u;i++){
            double tc=(i+0.5)/262144.0;int tx=(int)(tc*128.0);
            if(ref)tx=127-tx;
            int covered=avp_gpu_maze2_singles_source_col(tx,ref,&tx);
            check(covered==(ref?tc>=0.5:tc<0.5));
            AvpHiresLayoutR869 g;check(avp_hr_layout_r869(&p,13u*8u+ref*128u,0,tc,&g));
            if(!covered){check(g.visibility==1&&g.count==0);continue;}
            double u=avp_gpu_hires_wall_u(tx,tc,ref,1);
            check(fabs(u-tc)<1e-12);check(u>prev);prev=u;accepted++;
            check(avp_gpu_hires_wall_x(tx,tc,ref,1,w)==(int)(tc*w));
            double a,b;avp_hr_edges_r869(&p,tc,&a,&b);
            check(g.visibility==(b>a?2:0));
            if(b>a)check(g.lo==a&&g.hi==b);
        }
        check(accepted==131072u);
    }
    free(p.edges);free(rgb);free(alpha);
    if(argc>1){
        const char *names[]={"10.rgb","11.rgb","00.rgb"};
        for(unsigned k=0;k<3;k++){
            rgb=read_bytes(argv[1],names[k],n*3);alpha=k==2?read_bytes(argv[1],"00.alpha",n):NULL;p=(AvpHiresApertureR869){0};
            check(avp_hr_profile_r869(&p,rgb,alpha,w,h));unsigned open=0;double maxstep=0;
            for(unsigned x=0;x<w;x++){
                double a,b;avp_hr_edges_r869(&p,(x+0.5)/w,&a,&b);if(b>a){open++;check(a>=-64&&b<=64);}
                if(x&&p.edges[2*x+1]>p.edges[2*x]&&p.edges[2*x-1]>p.edges[2*x-2]){double q=fabs(p.edges[2*x]-p.edges[2*x-2]);if(q>maxstep)maxstep=q;}
            }
            check(open>w/2);printf("%s: %u/%u opening columns, maximum top-edge delta %.3f source rows\n",names[k],open,w,maxstep);free(p.edges);free(rgb);free(alpha);
        }
    }
    printf("PASS %u aperture/door/UV checks\n",checks);return 0;
}
