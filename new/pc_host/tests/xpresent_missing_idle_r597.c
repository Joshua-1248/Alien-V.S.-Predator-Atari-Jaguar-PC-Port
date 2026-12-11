/* Fault-injection library only, built in a private test directory. This is
 * NOT a real implementation of Present or a replacement system library. */
#include <X11/Xlib.h>
#include <stdint.h>
#include <stdio.h>
Bool XPresentQueryExtension(Display *d,int *opcode,int *event_base,int *error_base)
{ (void)d;*opcode=127;*event_base=0;*error_base=0;return True; }
XID XPresentSelectInput(Display *d,Window w,unsigned mask)
{ (void)d;(void)w;(void)mask;return 1; }
void XPresentFreeInput(Display *d,Window w,XID id)
{ (void)d;(void)w;(void)id;fprintf(stderr,"INJECT_PRESENT free_input\n"); }
void XPresentPixmap(Display *d,Window w,Pixmap p,uint32_t serial,
    unsigned long valid,unsigned long update,int x,int y,unsigned long target,
    unsigned long wait,unsigned long idle,uint32_t options,uint64_t msc,
    uint64_t divisor,uint64_t remainder,void *notifies,int count)
{
    (void)d;(void)w;(void)p;(void)serial;(void)valid;(void)update;(void)x;(void)y;
    (void)target;(void)wait;(void)idle;(void)options;(void)msc;(void)divisor;
    (void)remainder;(void)notifies;(void)count;
    fprintf(stderr,"INJECT_PRESENT deliberately withheld idle notification\n");
}
