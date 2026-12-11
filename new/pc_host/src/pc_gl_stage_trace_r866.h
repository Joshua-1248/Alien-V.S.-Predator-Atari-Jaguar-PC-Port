#ifndef AVP_GL_STAGE_TRACE_R866_H
#define AVP_GL_STAGE_TRACE_R866_H
#include "pc_diagnostics_r840.h"
/* CPU wall clock only. Flush each checkpoint before entering the next
 * driver operation, even if the operation never returns. No GL waits. */
typedef struct AvpGLStageTraceR866 {
    const char *stage;
    uint64_t start_ns, stage_ns;
} AvpGLStageTraceR866;
static inline void avp_gl_stage_begin_r866(AvpGLStageTraceR866 *t,AvpDiagR840 *d,
    int enabled,uint64_t now,const char *stage){
    t->stage=NULL;
    if(!enabled||!d->file||!(d->mask&DIAG_TIMING))return;
    t->start_ns=t->stage_ns=now;t->stage=stage;
    avp_diag_record_r840(d,DIAG_TIMING,now,"[OpenGL stages R866] begin %s\n",stage);
    avp_diag_flush_r840(d);
}
static inline void avp_gl_stage_mark_r866(AvpGLStageTraceR866 *t,AvpDiagR840 *d,
    uint64_t now,const char *next){
    if(!t->stage)return;
    const double elapsed=now>=t->stage_ns?(now-t->stage_ns)/1e6:0.;
    if(next)avp_diag_record_r840(d,DIAG_TIMING,now,"[OpenGL stages R866] %s %.3f ms; begin %s\n",t->stage,elapsed,next);
    else avp_diag_record_r840(d,DIAG_TIMING,now,"[OpenGL stages R866] %s %.3f ms; end total %.3f ms\n",t->stage,elapsed,now>=t->start_ns?(now-t->start_ns)/1e6:0.);
    t->stage=next;t->stage_ns=now;avp_diag_flush_r840(d);
}
#endif
