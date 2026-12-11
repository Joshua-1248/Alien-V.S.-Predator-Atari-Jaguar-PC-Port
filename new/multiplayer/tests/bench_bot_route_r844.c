/* R844 hybrid vs zero heuristic: cost/reachability equivalence and timing. */
#include "local_mp_bot.h"
#include "doors.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
static uint32_t seed=0x842843u;
static uint32_t rnd(void){seed=seed*1664525u+1013904223u;return seed>>8;}
static uint8_t cells[4096*8],flags[256],risk[4096],props[4096];
static uint64_t digest=UINT64_C(14695981039346656037);
static void add(unsigned v){digest=(digest^v)*UINT64_C(1099511628211);}
int main(int argc,char **argv){
    const int mode=argc>1 && strcmp(argv[1],"dijkstra")==0;
    const int compare=argc>1 && strcmp(argv[1],"compare")==0;
    unsigned different=0;
    const clock_t start=clock();
    unsigned count=0,valid=0;
    flags[1]=AVP_WB_SOLID;flags[2]=AVP_WB_DOOR;
    for(unsigned map=0;map<36;map++){
        unsigned w=map%3==0?64u:8u+rnd()%35u,h=map%3==0?64u:8u+rnd()%35u;
        AvpDoorAccessEntry access[4096]; unsigned na=0;
        memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);memset(props,0,sizeof props);
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            unsigned i=y*w+x,k=y*64+x; uint8_t *c=cells+i*8;
            c[5]=(map%4==0 || rnd()%17!=0);
            for(unsigned side=0;side<4;side++){
                unsigned r=rnd()%100;
                c[side]=map%4==0?0:r<6?1:r<10?2:0;
            }
            if(map%4!=0){
                c[6]=(uint8_t)(rnd()%3?0:50);c[7]=(uint8_t)(rnd()%3?0:10);
                if(rnd()%12==0)access[na++]=(AvpDoorAccessEntry){(u16)(i*8+6),(s16)((int)(rnd()%9)-4)};
                if(rnd()%12==0)access[na++]=(AvpDoorAccessEntry){(u16)(i*8+7),(s16)((int)(rnd()%9)-4)};
                if(rnd()%17==0)risk[k]=(uint8_t)(1+rnd()%8);
                if(rnd()%19==0)props[k]=1;
            }
        }
        AvpDoorLevelMeta meta={access,na,NULL,0,NULL,0};
        for(unsigned q=0;q<120;q++){
            unsigned sx=rnd()%w,sy=rnd()%h,gx=rnd()%w,gy=rnd()%h;
            AvpMpBotMap m={cells,w,h,flags,q%2?&meta:NULL,q%6,q%3?risk:NULL,q%4?props:NULL,q%5?0:1+rnd()%4096};
            AvpMpBotRoute r;
            int ok=mode?avp_mp_bot_route_dijkstra(&m,sx,sy,gx,gy,&r):avp_mp_bot_route(&m,sx,sy,gx,gy,&r);
            if(compare){
                AvpMpBotRoute ref;
                int ref_ok=avp_mp_bot_route_dijkstra(&m,sx,sy,gx,gy,&ref);
                if(ok!=ref_ok || r.valid!=ref.valid || r.cost!=ref.cost){
                    fprintf(stderr,"mismatch map=%u query=%u costs=%u/%u valid=%d/%d\n",map,q,r.cost,ref.cost,ok,ref_ok);return 1;
                }
                if(r.next_x!=ref.next_x || r.next_y!=ref.next_y || r.lookahead_valid!=ref.lookahead_valid || r.lookahead_x!=ref.lookahead_x || r.lookahead_y!=ref.lookahead_y)different++;
            }
            count++;valid+=(unsigned)ok;add((unsigned)ok);add(r.valid);add(r.requires_door_use);add(r.door_is_open);add(r.door_value);add(r.door_offset);add(r.next_x);add(r.next_y);add(r.lookahead_valid);add(r.lookahead_x);add(r.lookahead_y);add(r.cost);
        }
    }
    printf("routes=%u valid=%u digest=%016llx\n",count,valid,(unsigned long long)digest);
    if(compare)printf("equivalent reachability and cost; alternate waypoint routes=%u\n",different);
    fprintf(stderr,"CPU seconds %.6f\n",(double)(clock()-start)/CLOCKS_PER_SEC);
    return 0;
}
