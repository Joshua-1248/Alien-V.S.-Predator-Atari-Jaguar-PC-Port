#include "../src/pc_diagnostics_r840.h"
#include <assert.h>
int main(int argc,char **argv){
    assert(argc==2);char settings[1024],path[1024],readback[8192];
    assert(snprintf(settings,sizeof settings,"%s/settings.cfg",argv[1])>0);
    assert(avp_diag_path_r840(path,sizeof path,settings));remove(path);
    assert(!avp_diag_path_r840(path,sizeof path,"settings.cfg"));
    assert(!avp_diag_path_r840(path,4,settings));
    assert(avp_diag_category_r840("[OpenGL slow submit] x") == DIAG_TIMING);
    assert(avp_diag_category_r840("[OpenGL HUD gate] x") == DIAG_HUD);
    assert(avp_diag_category_r840("[OpenGL direct fallback] x") == DIAG_RENDER);
    assert(avp_diag_category_r840("[OpenGL resident bank] x") == DIAG_ART);
    assert(avp_diag_category_r840("[OpenGL terminal] x") == DIAG_MODAL);
    assert(avp_diag_category_r840("input pad=%x") == DIAG_GAME);
    assert(avp_diag_category_r840("[Shutdown] stopping audio worker") == DIAG_AUDIO);
    AvpDiagR840 d={0};assert(avp_diag_start_r840(&d,settings,DIAG_TIMING|DIAG_HUD,1000000000));
    avp_diag_record_r840(&d,DIAG_GAME,1000000001,"hidden test\n");
    avp_diag_record_r840(&d,DIAG_HUD,1000000001,"visible map %d\n",7);
    avp_diag_frame_r840(&d,1000000000);avp_diag_frame_r840(&d,1010000000);avp_diag_frame_r840(&d,1070000000);
    assert(d.samples==2&&d.sum_ns==70000000&&d.max_ns==60000000&&d.over16==1&&d.over33==1&&d.over50==1);
    avp_diag_hud_sample_r840(&d,2,1000000);avp_diag_hud_sample_r840(&d,2,3000000);
    avp_diag_frame_summary_r840(&d,1070000000);avp_diag_flush_r840(&d);assert(!d.failed);
    avp_diag_stop_r840(&d);assert(!d.file&&!d.failed);assert(avp_diag_start_r840(&d,settings,DIAG_GAME,2000000000));
    avp_diag_record_r840(&d,DIAG_GAME,2000000001,"second visible\n");avp_diag_stop_r840(&d);
    FILE *f=fopen(d.path,"r");assert(f);size_t n=fread(readback,1,sizeof readback-1,f);readback[n]=0;fclose(f);
    assert(strstr(readback,"AVP PC R867 diagnostics session")&&strstr(readback,"visible map 7")&&strstr(readback,"second visible")&&!strstr(readback,"hidden test")&&strstr(readback,"max 60.000 ms")&&strstr(readback,"automap: 2 views, mean 2.000 ms, max 3.000 ms"));
    assert(!avp_diag_start_r840(&d,"settings.cfg",DIAG_ALL,0)&&d.failed&&!d.file);
    puts("diagnostics category filtering, timing, append, flush, invalid path PASS");return 0;
}
