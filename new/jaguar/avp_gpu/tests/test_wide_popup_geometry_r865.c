/* R865 regression: native warning text must be a continuous, centered
 * 4:3 message plane independent of the 427-column Widescreen HUD artwork.
 * These retail strings cross the Predator/Marine centre-panel seam. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../wide_hud_geometry_r850.h"

typedef struct Viewport {unsigned width,height;} Viewport;
static const Viewport views[]={{1920,1080},{2560,1440},{1280,720},{3440,1440},{1024,768}};
static void fail(const char *msg,unsigned w,unsigned h,unsigned sp,unsigned at){
    fprintf(stderr,"FAIL: %s %ux%u species=%u source-x=%u\n",msg,w,h,sp,at);exit(1);
}
static unsigned centered_text_x(const char *msg,unsigned sp){
    const size_t n=strlen(msg);
    const unsigned chars=(unsigned)n*13u;
    return (sp==0u?64u:70u)+((192u-chars)/2u);
}
int main(void){
    const char *lines[]={"COMBI STICK","ATTAINED","DOOR JAMMED"};
    unsigned cases=0;
    for(unsigned v=0;v<sizeof(views)/sizeof(views[0]);v++){
        const unsigned w=views[v].width,h=views[v].height;
        const unsigned center=((uint64_t)h*4u+1u)/3u>w?w:((uint64_t)h*4u+1u)/3u;
        const unsigned left=(w-center)/2u;
        for(unsigned sp=0;sp<3u;sp++){
            for(unsigned m=0;m<3u;m++){
                const unsigned x0=centered_text_x(lines[m],sp),length=(unsigned)strlen(lines[m])*13u;
                const unsigned ny= m==0?64u:m==1?87u:110u;
                if(x0+length>320u)fail("bad test layout",w,h,sp,x0);
                /* A native ink column must be covered by the 4:3 message
                 * plane. There are NO seam-insertion holes or duplicate ink. */
                unsigned hits[320]={0};int first=-1,last=-1;
                for(unsigned x=0;x<w;x++){
                    const int nx=avp_wide_hud_popup_x_r865(x,w,h);
                    if(nx>=0){
                        if((unsigned)nx>=320u)fail("invalid x",w,h,sp,x);
                        if(nx>= (int)x0&&nx<(int)(x0+length)){
                            hits[nx]++;if(first<0)first=(int)x;last=(int)x;
                        }
                    }else if(x>=left&&x<left+center)fail("hole inside center",w,h,sp,x);
                }
                for(unsigned i=x0;i<x0+length;i++)if(!hits[i])fail("glyph column missing",w,h,sp,i);
                if(first<0||last<first)fail("missing message",w,h,sp,x0);
                for(unsigned x=(unsigned)first;x<=(unsigned)last;x++){
                    const int nx=avp_wide_hud_popup_x_r865(x,w,h);
                    if(nx<(int)x0||nx>=(int)(x0+length))fail("split message",w,h,sp,x);
                }
                /* Old seam mapper is explicitly not a popup mapper. The
                 * sample line crosses at least one seam in 16:9. */
                if(w>center && m==0 && (w==1920u||w==2560u||w==1280u)){
                    unsigned seam_holes=0;
                    for(unsigned x=left;x<left+center;x++){
                        int native=avp_wide_hud_popup_x_r865(x,w,h);
                        if(native<(int)x0||native>=(int)(x0+length))continue;
                        const unsigned ax=avp_wide_hud_art_x_r850(x,w);
                        if(avp_wide_hud_native_x_r850(sp,ax,ny)<0)seam_holes++;
                    }
                    if(!seam_holes)fail("test no longer crosses seam",w,h,sp,x0);
                }
                cases++;
            }
        }
    }
    printf("PASS: %u complete centered Widescreen message geometries (COMBI STICK / ATTAINED / DOOR JAMMED); 5 viewports, 3 species, no seam holes\n",cases);
    return 0;
}
