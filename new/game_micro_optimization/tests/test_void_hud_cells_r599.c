#include "jaguar/avp_gpu/texture_filter.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t random_state=0x49875332u;
static uint32_t rnd(void){random_state^=random_state<<13;random_state^=random_state>>17;random_state^=random_state<<5;return random_state;}
/* Deterministic callback with backdrop-dependent channel conversion. */
static uint32_t ink(void *unused,uint32_t p,uint16_t a){(void)unused;return (((p&0xff0000u)+(uint32_t)(a>>8)*65536u)&0xff0000u)|(((p&0xff00u)^((uint32_t)a<<4))&0xff00u)|((p+a)&255u);}
int main(void){
    const unsigned dims[][2]={{1,1},{320,228},{853,607},{1920,1080},{2560,1440}};
    const size_t native=320u*228u;
    uint32_t *before=malloc(native*4),*after=malloc(native*4);
    AvpHudRmwOps *ops=calloc(native,sizeof(*ops));assert(before&&after&&ops);
    size_t checked=0;
    for(unsigned d=0;d<sizeof dims/sizeof dims[0];d++){
        const unsigned w=dims[d][0],h=dims[d][1],stride=w+7;
        const size_t n=(size_t)w*h,mn=(size_t)stride*h;
        uint32_t *a=malloc(n*4),*b=malloc(n*4),*ma=malloc(mn*4),*mb=malloc(mn*4);assert(a&&b&&ma&&mb);
        for(unsigned t=0;t<10;t++){
            for(size_t i=0;i<native;i++){
                before[i]=t==0?0u:t==1?0xff000000u:t==2?rnd():(rnd()%5?0u:rnd());
                after[i]=before[i];ops[i].count=0;
                if(t==0||t==1||rnd()%3==0){ops[i].count=1;ops[i].ink[0]=0x1234;after[i]=ink(NULL,after[i],0x1234);}
                else if(rnd()%5==0){ops[i].count=2;ops[i].ink[0]=0xabcd;ops[i].ink[1]=0x2345;after[i]=ink(NULL,ink(NULL,after[i],0xabcd),0x2345);}
                else if(rnd()%11==0)after[i]=rnd();
                if(t==5 && rnd()%19==0){ops[i].count=AVP_HUD_REPLAY_MAX_INKS+1;after[i]=rnd();}
                /* Every 2x2 coverage pattern, varying masks/ink colors,
                 * zero and nonzero native backgrounds, plus invalid ops. */
                if(t>=6){
                    unsigned x=i%320u,y=i/320u;
                    unsigned cell=((x/2u)+17u*(y/2u))&15u;
                    unsigned bit=(x&1u)+2u*(y&1u);
                    before[i]=(t==8 && i%5u==0)?rnd():0u;
                    after[i]=before[i];ops[i].count=0;
                    if(cell&(1u<<bit)){
                        if(t==9){after[i]=rnd();ops[i].count=AVP_HUD_REPLAY_MAX_INKS+1;}
                        else{ops[i].count=1;ops[i].ink[0]=(uint16_t)(rnd()|1u);after[i]=ink(NULL,before[i],ops[i].ink[0]);}
                    }
                }
            }
            for(size_t i=0;i<n;i++)a[i]=t==0?0u:t==1?0xff000000u:t==2?rnd():t>=6&&t!=8?0u:rnd()%5?0u:rnd();
            for(size_t i=0;i<mn;i++)ma[i]=rnd();
            memcpy(b,a,n*4);memcpy(mb,ma,mn*4);
            avp_filter_hud_replay(a,w,h,before,after,ops,ink,NULL,t&1?ma:NULL,stride);
            avp_filter_hud_replay_r598(b,w,h,before,after,ops,ink,NULL,t&1?mb:NULL,stride,1);
            assert(!memcmp(a,b,n*4));assert(!memcmp(ma,mb,mn*4));checked+=n;
        }
        free(a);free(b);free(ma);free(mb);
    }
    free(ops);free(before);free(after);printf("PASS %zu exact filtered HUD pixels and corresponding padded coverage masks\n",checked);
}
