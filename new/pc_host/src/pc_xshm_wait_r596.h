#ifndef AVP_PC_XSHM_WAIT_R596_H
#define AVP_PC_XSHM_WAIT_R596_H
#include <poll.h>
#include <time.h>
/* X11 owner thread only. A completion event acknowledges the server's read;
 * XSync(False) is the fallback ordering barrier, not a speculative release.
 * Leave unrelated input/resize events queued. Return 1 on barrier fallback. */
static inline void avp_xshm_drain_r596(Display *d,int type,XID a,XID b,int busy[2])
{
    XEvent e;
    while(XCheckTypedEvent(d,type,&e)){
        const XShmCompletionEvent *done=(const XShmCompletionEvent *)&e;
        if(done->shmseg==a)busy[0]=0;
        if(done->shmseg==b)busy[1]=0;
    }
}
static inline unsigned long long avp_xshm_clock_r596(void)
{
    struct timespec ts;
    if(clock_gettime(CLOCK_MONOTONIC,&ts)!=0)return 0;
    return (unsigned long long)ts.tv_sec*1000000000ull+(unsigned long long)ts.tv_nsec;
}
static inline int avp_xshm_wait_writer_r596(Display *d,int type,XID a,XID b,
                                             int busy[2],unsigned next)
{
    if(!busy[next])return 0;
    avp_xshm_drain_r596(d,type,a,b,busy);
    if(!busy[next])return 0;
    const unsigned long long start=avp_xshm_clock_r596();
    while(busy[next]){
        const unsigned long long now=avp_xshm_clock_r596();
        if(!start || now<start || now-start>=2000000ull)break;
        struct pollfd pfd={ConnectionNumber(d),POLLIN,0};
        const int ms=(int)((2000000ull-(now-start)+999999ull)/1000000ull);
        if(poll(&pfd,1,ms)<=0 || (pfd.revents&(POLLERR|POLLHUP|POLLNVAL)))break;
        avp_xshm_drain_r596(d,type,a,b,busy);
    }
    if(!busy[next])return 0;
    XSync(d,False);
    avp_xshm_drain_r596(d,type,a,b,busy);
    busy[0]=busy[1]=0;
    return 1;
}
#endif
