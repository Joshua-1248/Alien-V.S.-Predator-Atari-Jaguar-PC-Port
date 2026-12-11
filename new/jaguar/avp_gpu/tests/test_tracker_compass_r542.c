/* Differential test: compare actual PC line setup and rasterization to
 * original retail GPU Blitter commands captured by the reference machine. */
#include "../software_renderer.c"
#include <assert.h>
#include <stdio.h>
static s32 s16word(unsigned w){return (w&0x8000u)?(s32)(w&0xffffu)-65536:(s32)(w&0xffffu);}
static void check_frame(AvpTrackerCanvas *ref,s32 sn,s32 cs,unsigned *pixels)
{
    AvpTrackerCanvas got={{0}},native={{0}};
    tracker_draw_compass_q15(&got,sn,cs);
    assert(!memcmp(&got,ref,sizeof got));
    /* Capture turn steps are integral original heading words. Validate
     * production angle-to-ROM-sine dispatch as well as line setup. */
    double a=atan2((double)sn,(double)cs);
    u16 heading=(u16)(s32)lrint(a*(65536.0/(2.0*M_PI)));
    assert(sin_d0(heading)==sn&&cos_d0(heading)==cs);
    tracker_draw_compass(NULL,&native,cos(-a),sin(-a));
    assert(!memcmp(&native,ref,sizeof native));
    *pixels+=(unsigned)sizeof got.pixel;
}
int main(int argc,char **argv)
{
    assert(argc==2);FILE *f=fopen(argv[1],"r");assert(f);
    char buf[2048]; unsigned frame=0,frames=0,segments=0,i=0,pixels=0;
    s32 sn=0,cs=0;AvpTrackerCanvas ref={{0}};
    while(fgets(buf,sizeof buf,f)){
        unsigned field,index;int off=0;
        if(sscanf(buf,"field=%u index=%u%n",&field,&index,&off)!=2)continue;
        unsigned v[19];const char *p=buf+off;
        for(unsigned j=0;j<19;j++){assert(sscanf(p," %x%n",&v[j],&off)==1);p+=off;}
        if(v[0]!=0x10000u||v[16]!=0xeaeaeaeau||v[17]!=0xeaeaeaeau)continue;
        if(field!=frame){if(i){assert(i==29);check_frame(&ref,sn,cs,&pixels);frames++;}frame=field;i=0;memset(&ref,0,sizeof ref);}
        s32 x=(s32)((v[4]&65535u)*65536u+(v[5]&65535u));
        s32 y=(s32)((v[4]>>16)*65536u+(v[5]>>16));
        s32 dx=s16word(v[6])*65536+(s32)(v[7]&65535u);
        s32 dy=s16word(v[6]>>16)*65536+(s32)(v[7]>>16);
        unsigned count=v[1]&65535u;assert(i<29);
        if(i==0){s32 xx=x-(64*65536+32768),yy=y-(154*65536+32768);int r=hypot(xx,yy)>20*65536?29:14;assert(xx%(2*r)==0&&yy%(2*r)==0);sn=xx/(2*r);cs=-yy/(2*r);}
        TrackerCompassLine l=tracker_compass_line(i,sn,cs);
        assert(l.x==x&&l.y==y&&l.dx==dx&&l.dy==dy&&l.count==count);
        for(unsigned k=0;k<count;k++,x+=dx,y+=dy){unsigned px=(unsigned)x/65536,py=(unsigned)y/65536;if(px>=16&&px<112&&py>=111&&py<200)ref.pixel[(py-111)*112+px-16]=0xea;}
        i++;segments++;
    }
    fclose(f);assert(i==29);check_frame(&ref,sn,cs,&pixels);frames++;
    assert(frames>=17&&segments==29*frames);
    printf("PASS: %u retail fields, %u exact line commands, %u indexed canvas pixel comparisons per path (Q15 and native heading)\n",frames,segments,pixels);
    return 0;
}
