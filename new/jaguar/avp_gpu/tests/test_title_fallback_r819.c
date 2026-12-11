/* R819: synthetic title fallback test; no cartridge data. */
#include "jaguar/avp_gpu/frontend_renderer.h"
#include "pc/pc_title_reference.h"
#include "jaguar/framebuffer.h"
#include "jaguar/cry.h"
#include "mjp.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
char mjp_games[4]="xxx";
static AvpAvpGpuState st;
static uint8_t bg[320u*280u*3u], logo[320u*122u*3u], stamp[96u*40u*3u], pred[160u*40u*3u];
static uint32_t pixels[320u*254u], prior[320u*254u];
static size_t colored(void){size_t n=0;for(size_t i=0;i<320u*254u;i++)n+=pixels[i]!=0;return n;}
int main(void){
    AvpJaguarFramebuffer fb={320u,254u,pixels};
    st.frontend_img[0][0]=(AvpGpuRgbImage){.width=320,.height=280,.rgb=bg};st.frontend_loaded[0][0]=1;
    st.frontend_img[0][3]=(AvpGpuRgbImage){.width=320,.height=122,.rgb=logo};st.frontend_loaded[0][3]=1;
    for(size_t i=0;i<320u*122u;i++)logo[3*i+1]=255;
    st.frontend_title_splash=1;st.frontend_title_reveal_tick=AVP_PC_TITLE_ALIEN_STAMP-1;
    avp_gpu_frontend_present(&st,&fb,AVP_MJP_TITLE,0);assert(colored()>0);memcpy(prior,pixels,sizeof prior);
    for(unsigned t=AVP_PC_TITLE_ALIEN_STAMP;t<AVP_PC_TITLE_PREDATOR_VISIBLE;t++){
        st.frontend_title_reveal_tick=t;avp_gpu_frontend_present(&st,&fb,AVP_MJP_TITLE,0);assert(!memcmp(pixels,prior,sizeof prior));
    }
    /* A valid opaque stamp must still win exactly at the original tick. */
    for(size_t i=0;i<96u*40u;i++)stamp[3*i]=255;
    st.frontend_img[0][5]=(AvpGpuRgbImage){.width=96,.height=40,.rgb=stamp};st.frontend_loaded[0][5]=1;
    st.frontend_title_reveal_tick=AVP_PC_TITLE_ALIEN_STAMP;avp_gpu_frontend_present(&st,&fb,AVP_MJP_TITLE,0);
    assert(colored()==96u*40u);assert(pixels[47u*320u+15u]>>16);assert(!pixels[47u*320u+14u]);
    /* Malformed dimensions are treated as unavailable, not as a valid stamp. */
    st.frontend_img[0][5].width=95;avp_gpu_frontend_present(&st,&fb,AVP_MJP_TITLE,0);assert(!memcmp(pixels,prior,sizeof prior));
    /* Guard against crossing rows or the allocation in narrow render targets. */
    st.frontend_img[0][5].width=96;st.frontend_img[0][6]=(AvpGpuRgbImage){.width=160,.height=40,.rgb=pred};st.frontend_loaded[0][6]=1;
    st.frontend_title_reveal_tick=AVP_PC_TITLE_PREDATOR_STAMP;
    uint32_t tiny[64u*74u+8u];for(size_t i=0;i<sizeof tiny/sizeof tiny[0];i++)tiny[i]=0xdeadbeefu;
    AvpJaguarFramebuffer narrow={64u,74u,tiny};avp_gpu_frontend_present(&st,&narrow,AVP_MJP_TITLE,0);
    for(size_t i=64u*74u;i<sizeof tiny/sizeof tiny[0];i++)assert(tiny[i]==0xdeadbeefu);
    puts("R819 missing/malformed ALIEN stamp retention, original valid stamp, narrow framebuffer guard PASS");
    return 0;
}
