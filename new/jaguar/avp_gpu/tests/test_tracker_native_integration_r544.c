/* Actual native scanner integration with captured retail world positions. */
#include "../software_renderer.c"
#include <stdio.h>
#include <inttypes.h>
AvpAmp level1amps[AVP_NUM_AMPS];
#define CHECK(c) do{if(!(c)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#c);return 1;}}while(0)
int main(int argc,char **argv)
{
    CHECK(argc==2);FILE *f=fopen(argv[1],"r");CHECK(f);
    char line[1024];unsigned count=0,visible=0,old_cardinal_diff=0;
    u16 heading=0;int32_t last_cs=INT32_MIN,last_sn=INT32_MIN;
    AvpAmp *a=&level1amps[0];a->host_static=1;a->flags=1u<<AMP_MOTION;
    while(fgets(line,sizeof line,f)){
        if(strncmp(line,"transform ",10))continue;
        uint64_t field;uint32_t wx,wy,px,py,cs,sn,packed;
        CHECK(sscanf(line,"transform field=%" SCNu64 " wx=%" SCNx32 " wy=%" SCNx32 " px=%" SCNx32 " py=%" SCNx32 " cos=%" SCNx32 " sin=%" SCNx32 " packed=%" SCNx32,&field,&wx,&wy,&px,&py,&cs,&sn,&packed)==8);
        int32_t c=avp_tracker_signed32(cs),s=avp_tracker_signed32(sn);
        if(c!=last_cs||s!=last_sn){
            int found=0;
            for(unsigned i=0;i<65536u;i++)if(cos_d0((u16)i)==c&&sin_d0((u16)i)==s){heading=(u16)i;found=1;break;}
            CHECK(found);last_cs=c;last_sn=s;
        }
        int16_t x=avp_tracker_signed16(packed>>16),z=avp_tracker_signed16(packed);
        unsigned ax=x<0?-(int)x:x,az=z<0?-(int)z:z;
        unsigned d=768u*(ax>az?ax:az)+256u*(ax>az?az:ax);
        if(d>=AVP_TRACKER_MAX_Q16)d=AVP_TRACKER_MAX_Q16;else visible++;
        a->xpos=avp_tracker_signed32(wx);a->ypos=avp_tracker_signed32(wy);
        CHECK(avp_gpu_tracker_nearest_contact(px,py,(u32)heading<<16)==d);
        if((!c||!s)&&d<AVP_TRACKER_MAX_Q16){
            double dx=(double)avp_tracker_signed32(wx-px)/65536.0;
            double dy=(double)avp_tracker_signed32(wy-py)/65536.0;
            double r=-(double)heading*(2*M_PI/65536.0);
            double old=avp_gpu_tracker_contact_metres(-dx*sin(r)+dy*cos(r),dx*cos(r)+dy*sin(r));
            if((u32)lrint(old*65536.0)!=d)old_cardinal_diff++;
        }
        count++;
    }
    fclose(f);CHECK(count>0&&visible>0);
    a->flags=0;CHECK(avp_gpu_tracker_nearest_contact(0,0,0)==AVP_TRACKER_MAX_Q16);
    printf("PASS: actual native nearest-distance scanner matches %u captured actor transforms (%u in range); %u cardinal examples differ from old float calculation at matching table heading\n",count,visible,old_cardinal_diff);
    return 0;
}
