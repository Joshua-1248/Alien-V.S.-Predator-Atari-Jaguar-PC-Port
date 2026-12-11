/* R845 white-box comparison against the R844 observation/refuge routines.
 * The acid predicate is a synthetic stand-in for the native mode identity;
 * the real production call remains avp_amp_is_acid_puddle. */
#include "../local_mp_walktest.c"
#include <assert.h>
#include <time.h>
static void acid_mode(AvpAmp *a){(void)a;}
int avp_amp_is_acid_puddle(const AvpAmp *a){return a && !a->host_static && a->mode==acid_mode;}
static void reference_props(const AvpMpNativeWorld *world,
                               AvpMpBotObservation *view,
                               uint8_t prop_risk[4096])
{
    uint8_t observed[AVP_NUM_AMPS]={0};
    memset(prop_risk,0,4096u);
    view->prop_count=0u;
    view->prop_saturated=0u;
    /* COLLIDE.S consults registered grid IDs, NOT every rendered sprite.
     * An inactive/collected or stale grid ID cannot block the player. */
    for(unsigned y=0;y<64u;y++)for(unsigned x=0;x<64u;x++){
        unsigned owner=world->amp.collmap[y*64u+x];
        const AvpAmp *a;
        uint32_t half;
        if(!owner||owner>AVP_NUM_AMPS||observed[owner-1u])continue;
        a=&world->amp.actors[owner-1u];
        if((!a->mode&&!a->host_static)||((u32)a->xpos>>16)!=x||
           ((u32)a->ypos>>16)!=y)continue;
        half=walk_bot_amp_halfwidth(a->creature);
        if(!half)continue;
        observed[owner-1u]=1u;
        prop_risk[y*64u+x]=1u;
        if(view->prop_count<AVP_MP_BOT_WORLD_NEAR_PROPS &&
           walk_bot_distance(view->x,view->y,
                   (u32)a->xpos,(u32)a->ypos)<
                   ((uint64_t)3u<<16)*((uint64_t)3u<<16)){
            AvpMpBotProp *p=&view->props[view->prop_count++];
            p->x=(u32)a->xpos;p->y=(u32)a->ypos;p->halfwidth=half;
        }
    }
    view->prop_saturated=(view->prop_count>=AVP_MP_BOT_WORLD_NEAR_PROPS);
}
int reference_refuge(const AvpMpBotMap *map,unsigned sx,unsigned sy,
    unsigned threat_x,unsigned threat_y,unsigned *rx,unsigned *ry)
{
    static const int off[8][2]={{-1,0},{1,0},{0,-1},{0,1},
                                  {-1,-1},{1,-1},{-1,1},{1,1}};
    const int64_t ax=(int64_t)sx-(int64_t)threat_x;
    const int64_t ay=(int64_t)sy-(int64_t)threat_y;
    const int64_t start_d=ax*ax+ay*ay;
    int64_t best=INT64_MIN;
    int found=0;
    if(!map||!map->cells||!rx||!ry||sx>=map->width||sy>=map->height)
        return 0;
    /* Radius-4 and radius-6 goals cost at least 40 and 60, respectively. */
    { const unsigned radius=2u;
        for(unsigned d=0;d<8u;d++){
            int x=(int)sx+(int)radius*off[d][0];
            int y=(int)sy+(int)radius*off[d][1];
            AvpMpBotRoute route={0};
            int64_t dx,dy,dist,merit;
            if(x<0||y<0||x>=(int)map->width||y>=(int)map->height)
                continue;
            dx=(int64_t)x-(int64_t)threat_x;
            dy=(int64_t)y-(int64_t)threat_y;
            dist=dx*dx+dy*dy;
            if(dist<=start_d+2 ||
               !avp_mp_bot_route(map,sx,sy,(unsigned)x,(unsigned)y,&route) ||
               !route.valid || route.cost>24u)continue;
            /* Value separation but penalize long paths; don't try a long
             * circuit through the enemy just to gain one extra cell. */
            merit=dist*12-(int64_t)route.cost*5;
            if(!found || merit>best){
                found=1;best=merit;*rx=(unsigned)x;*ry=(unsigned)y;
            }
        }
    }
    return found;
}

static AvpMpNativeWorld worlds[2];
static WalkBotWorldCache cache;
static uint8_t cells[4096*8],flags[256],risk[4096],props[4096];
static uint32_t seed=0x845123u;
static unsigned rnd(void){seed=seed*1664525u+1013904223u;return seed>>8;}
static volatile unsigned checksum;
static void populate(AvpMpNativeWorld *w,unsigned crowded){
    memset(w,0,sizeof *w);
    for(unsigned i=0;i<AVP_NUM_AMPS;i++){
        unsigned x=crowded?28+rnd()%7:rnd()%64,y=crowded?28+rnd()%7:rnd()%64;
        AvpAmp *a=&w->amp.actors[i];
        a->xpos=(x<<16)|(rnd()&65535u);a->ypos=(y<<16)|(rnd()&65535u);
        a->creature=rnd()%40;a->host_static=(i%5!=0);
        if(!a->host_static && i%10==0)a->mode=acid_mode;
        w->amp.collmap[y*64+x]=(u16)(i+1);
        if(i%7==0)w->amp.collmap[rnd()%4096]=(u16)(i+1); /* stale owner */
    }
}
static void reference(const AvpMpNativeWorld *w,unsigned species,AvpMpBotObservation *v,uint8_t *ar,uint8_t *pr){
    if(species==AVP_MP_ALIEN){memset(ar,0,4096);v->acid_count=0;}else walk_bot_mark_acid(w,ar,v);
    reference_props(w,v,pr);
}
static void compare_world(const AvpMpNativeWorld *w,unsigned species,unsigned x,unsigned y){
    AvpMpBotObservation a={0},b={0};uint8_t ar[4096],pr[4096],br[4096],qr[4096];
    a.x=b.x=x;a.y=b.y=y;
    reference(w,species,&a,ar,pr);walk_bot_world_observe(&cache,w,species,&b,br,qr);
    assert(!memcmp(ar,br,4096)&&!memcmp(pr,qr,4096));
    assert(a.acid_count==b.acid_count && a.prop_count==b.prop_count && a.prop_saturated==b.prop_saturated);
    assert(!memcmp(a.acid,b.acid,a.acid_count*sizeof a.acid[0]));
    assert(!memcmp(a.props,b.props,a.prop_count*sizeof a.props[0]));
    memset(br,3,4096); /* private acid edits must not leak */
}
int main(void){
    unsigned cases=0,rcases=0,valid=0;
    for(unsigned pass=0;pass<40;pass++){
        populate(&worlds[0],pass%2);populate(&worlds[1],pass%2);
        for(unsigned q=0;q<64;q++){
            AvpMpNativeWorld *w=&worlds[q%13==0];
            if(q%11==0)w->amp.actors[q].xpos^=32768;
            if(q%17==0)w->amp.collmap[q]=0;
            if(q%19==0)w->amp.actors[q].mode=acid_mode;
            unsigned x=pass%2?31*65536+rnd()%65536:rnd()%4194304,y=pass%2?31*65536+rnd()%65536:rnd()%4194304;
            compare_world(w,q%3,x,y);cases++;
        }
    }
    flags[1]=AVP_WB_SOLID;flags[2]=AVP_WB_DOOR;
    for(unsigned pass=0;pass<40;pass++){
        unsigned w=pass%4==0?64:5+rnd()%25,h=pass%4==0?64:5+rnd()%25;
        memset(cells,0,sizeof cells);memset(risk,0,sizeof risk);memset(props,0,sizeof props);
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            unsigned i=y*w+x,k=y*64+x;uint8_t *c=cells+8*i;
            c[5]=pass%3==0 || rnd()%17!=0;
            for(unsigned d=0;d<4;d++){unsigned r=rnd()%100;c[d]=pass%3==0?0:r<8?1:r<13?2:0;}
            c[6]=(uint8_t)(rnd()%3?0:50);c[7]=(uint8_t)(rnd()%3?0:10);
            if(pass%3 && rnd()%11==0)risk[k]=(uint8_t)(1+rnd()%8);
            if(pass%3 && rnd()%13==0)props[k]=1;
        }
        for(unsigned q=0;q<128;q++){
            unsigned x=rnd()%w,y=rnd()%h,tx=rnd()%w,ty=rnd()%h,ax=999,ay=999,bx=999,by=999;
            AvpMpBotMap m={cells,w,h,flags,NULL,q%6,q%3?risk:NULL,q%4?props:NULL,q%5?0:1+rnd()%4096};
            int a=reference_refuge(&m,x,y,tx,ty,&ax,&ay),b=avp_mp_bot_pick_refuge(&m,x,y,tx,ty,&bx,&by);
            assert(a==b && ax==bx && ay==by);rcases++;valid+=a;
        }
    }
    printf("world observations=%u, refuge choices=%u, valid=%u: all exact matches\n",cases,rcases,valid);
    populate(&worlds[0],0);
    for(unsigned mode=0;mode<2;mode++){
        const clock_t start=clock();
        for(unsigned pass=0;pass<400;pass++){
            cache.world=NULL;
            for(unsigned q=0;q<64;q++){
                AvpMpBotObservation v={0};uint8_t ar[4096],pr[4096];v.x=(q*77321u)%4194304;v.y=(q*193333u)%4194304;
                if(mode)walk_bot_world_observe(&cache,&worlds[0],q%3,&v,ar,pr);else reference(&worlds[0],q%3,&v,ar,pr);
                checksum+=v.acid_count+v.prop_count+ar[q]+pr[q];
            }
        }
        printf("%s 25600 world observations CPU seconds %.6f checksum %u\n",mode?"R845":"R844",(double)(clock()-start)/CLOCKS_PER_SEC,checksum);checksum=0;
    }
    return 0;
}
