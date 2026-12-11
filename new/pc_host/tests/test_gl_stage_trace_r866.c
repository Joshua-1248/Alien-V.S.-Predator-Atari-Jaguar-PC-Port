/* ROM-free, GL-free test of the production stage recorder. */
#include "../src/pc_gl_stage_trace_r866.h"
#include <assert.h>
static void read_log(AvpDiagR840 *d,char *out,size_t cap){
    /* Independent reader proves checkpoint visibility before stage returns. */
    FILE *reader=fopen(d->path,"r");assert(reader);
    size_t n=fread(out,1,cap-1,reader);out[n]=0;fclose(reader);
}
int main(int argc,char **argv){
    assert(argc==2);
    AvpDiagR840 d={0};AvpGLStageTraceR866 t={0};char out[4096];
    avp_gl_stage_begin_r866(&t,&d,1,1000000,"disabled");assert(!t.stage);
    assert(avp_diag_start_r840(&d,argv[1],DIAG_TIMING,1000000));
    avp_gl_stage_begin_r866(&t,&d,0,1000000,"disabled");assert(!t.stage);
    avp_gl_stage_mark_r866(&t,&d,2000000,"not recorded");
    avp_gl_stage_begin_r866(&t,&d,1,2000000,"shader");
    read_log(&d,out,sizeof out);assert(strstr(out,"begin shader"));
    avp_gl_stage_mark_r866(&t,&d,17502000000ULL,"upload");
    read_log(&d,out,sizeof out);assert(strstr(out,"shader 17500.000 ms; begin upload"));
    avp_gl_stage_mark_r866(&t,&d,17505000000ULL,"rejected cleanup");
    avp_gl_stage_mark_r866(&t,&d,17506000000ULL,NULL);assert(!t.stage);
    read_log(&d,out,sizeof out);assert(strstr(out,"upload 3.000 ms; begin rejected cleanup"));
    assert(strstr(out,"rejected cleanup 1.000 ms; end total 17504.000 ms"));
    assert(!strstr(out,"disabled")&&!strstr(out,"not recorded"));
    avp_diag_stop_r840(&d);remove(d.path);
    assert(avp_diag_start_r840(&d,argv[1],DIAG_ART,2000000));
    avp_gl_stage_begin_r866(&t,&d,1,3000000,"masked");assert(!t.stage);
    read_log(&d,out,sizeof out);assert(!strstr(out,"begin masked"));
    avp_diag_stop_r840(&d);remove(d.path);
    puts("PASS R866 stage timing, cold/disabled/masked paths, independent reader flush and rejection cleanup");
    return 0;
}
