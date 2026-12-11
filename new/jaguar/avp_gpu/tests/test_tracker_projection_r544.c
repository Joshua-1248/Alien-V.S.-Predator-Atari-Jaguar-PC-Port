/* Compare fixed-point projection with the original executed GPU's contact inputs. */
#include "../tracker_contact_q8_r544.h"
#include <stdio.h>
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>
#define CHECK(c) do{if(!(c)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#c);return 1;}}while(0)
int main(int argc,char **argv){
    CHECK(argc==2);FILE *f=fopen(argv[1],"r");CHECK(f);
    char line[1024];unsigned count=0,old_matches=0,nearest_checks=0,transforms=0,visible_transforms=0,old_transform_mismatches=0;
    uint64_t prevfield=UINT64_MAX;uint32_t running_nearest=AVP_TRACKER_MAX_Q16;
    while(fgets(line,sizeof line,f)){
        if(!strncmp(line,"transform ",10)){
            uint64_t field;uint32_t wx,wy,px,py,cs,sn,packed;
            CHECK(sscanf(line,"transform field=%" SCNu64 " wx=%" SCNx32 " wy=%" SCNx32 " px=%" SCNx32 " py=%" SCNx32 " cos=%" SCNx32 " sin=%" SCNx32 " packed=%" SCNx32,&field,&wx,&wy,&px,&py,&cs,&sn,&packed)==8);
            CHECK(avp_tracker_camera_q8(wx,wy,px,py,avp_tracker_signed32(cs),avp_tracker_signed32(sn))==packed);
            AvpTrackerContactQ8 p;
            if(avp_tracker_project_world(wx,wy,px,py,avp_tracker_signed32(cs),avp_tracker_signed32(sn),&p))visible_transforms++;
            /* Float rotation with the same measured Q15 basis, rounded after
               rotation, is an illustrative comparison (not exact R542 angle). */
            double dx=(double)avp_tracker_signed32(wx-px)/256.0,dy=(double)avp_tracker_signed32(wy-py)/256.0;
            double c=(double)avp_tracker_signed32(cs)/32768.0,si=(double)avp_tracker_signed32(sn)/32768.0;
            uint32_t old=((uint32_t)lrint(dy*c+dx*si)<<16)|((uint32_t)lrint(dx*c-dy*si)&65535u);
            if(old!=packed)old_transform_mismatches++;
            transforms++;continue;
        }
        if(strncmp(line,"contact ",8))continue;
        uint64_t field;uint32_t packed,dist,nearest,dest,pc;unsigned cell;
        CHECK(sscanf(line,"contact field=%" SCNu64 " packed=%" SCNx32 " distance=%" SCNx32 " nearest=%" SCNx32 " dest=%" SCNx32 " cell=%u pc=%" SCNx32,&field,&packed,&dist,&nearest,&dest,&cell,&pc)==7);
        CHECK(pc==0xf0355cu);
        int16_t x=(int16_t)(packed>>16),z=(int16_t)(packed&65535u);
        AvpTrackerContactQ8 p;CHECK(avp_tracker_project_q8(x,z,&p));
        CHECK(p.distance==dist&&p.x==(int)(dest&65535u)&&p.y==(int)(dest>>16)&&p.phase==cell);
        if(field!=prevfield){running_nearest=AVP_TRACKER_MAX_Q16;prevfield=field;}
        if(dist<running_nearest)running_nearest=dist;
        CHECK(nearest==running_nearest);nearest_checks++;
        double lat=x/256.0,fwd=z/256.0;
        double a=fabs(lat*3.0),b=fabs(fwd*3.0),d=(a>b?a:b)+(a>b?b:a)/3.0;
        const double scale=597.0/256.0;
        if((uint32_t)lrint(d*65536.0)==dist&&60+lrint(lat*3.0*scale)==p.x&&151-lrint(fwd*3.0*scale)==p.y)old_matches++;
        count++;
    }
    fclose(f);CHECK(count>0);printf("PASS: %u original contact commands; %u nearest-register checks; R542 with identical Q8 inputs agrees on %u\n",count,nearest_checks,old_matches);
    CHECK(transforms>0);printf("PASS: %u original camera transforms, %u in range; illustrative floating rotation differs in %u\n",transforms,visible_transforms,old_transform_mismatches);
    uint64_t tested=0,visible=0;
    for(int x=-1281;x<=1281;x++)for(int z=-1281;z<=1281;z++){
        AvpTrackerContactQ8 p;int ax=abs(x),az=abs(z),big=ax>az?ax:az,small=ax<az?ax:az;
        unsigned d=768u*(unsigned)big+256u*(unsigned)small;
        int drawn=avp_tracker_project_q8((int16_t)x,(int16_t)z,&p);
        CHECK(drawn==(d<AVP_TRACKER_MAX_Q16));
        if(drawn){CHECK(p.distance==d&&p.x==60+(int)floor(x*1791.0/65536.0+0.5)&&p.y==151+(int)floor(-z*1791.0/65536.0+0.5)&&p.phase==((unsigned)(ax|az)&7u));visible++;}tested++;
    }
    AvpTrackerContactQ8 p;
    CHECK(!avp_tracker_project_q8(INT16_MIN,0,&p));CHECK(!avp_tracker_project_q8(INT16_MAX,INT16_MAX,&p));
    CHECK(!avp_tracker_project_host(NAN,0,&p));CHECK(!avp_tracker_project_host(0,INFINITY,&p));
    CHECK(!avp_tracker_project_host(5,0,&p));CHECK(avp_tracker_project_host(0,0,&p)&&p.x==60&&p.y==151&&p.distance==0);
    printf("PASS: %" PRIu64 " Q8 coordinate pairs, %" PRIu64 " within strict 15m range; extremes and adapter guards PASS\n",tested,visible);
    return 0;
}
