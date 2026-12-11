#define _GNU_SOURCE
#include <X11/Xlib.h>
#include <dlfcn.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/resource.h>
#include <stdint.h>
static double first,prev,sum,max;static unsigned frames,over50,over100,titles;static unsigned long long samples,black;
static double clock_s(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static void frame(XImage *im,unsigned w,unsigned h){if(w<1200||h<700)return;double t=clock_s();if(!first){first=t;return;}if(t-first<3)return;
 if(!prev){prev=t;return;}double dt=(t-prev)*1000;prev=t;sum+=dt;if(dt>max)max=dt;if(dt>50)over50++;if(dt>100)over100++;frames++;
 if((frames%16)==0 && im->bits_per_pixel==32){for(unsigned y=0;y<h;y+=32)for(unsigned x=0;x<w;x+=32){uint32_t v=*(uint32_t*)(im->data+y*im->bytes_per_line+x*4);samples++;if((v&0xffffff)==0)black++;}}
 if(sum>5000){struct rusage r;getrusage(RUSAGE_SELF,&r);fprintf(stderr,"VOIDBENCH frames=%u fps=%.2f max_gap_ms=%.3f over50=%u over100=%u black_samples=%llu/%llu game_cpu_s=%.3f title_requests=%u\n",frames,frames*1000/sum,max,over50,over100,black,samples,r.ru_utime.tv_sec+r.ru_utime.tv_usec/1e6+r.ru_stime.tv_sec+r.ru_stime.tv_usec/1e6,titles);fflush(stderr);_exit(0);}}
Bool XShmPutImage(Display*d,Drawable dr,GC gc,XImage*i,int sx,int sy,int dx,int dy,unsigned w,unsigned h,Bool event){static Bool(*fn)(Display*,Drawable,GC,XImage*,int,int,int,int,unsigned,unsigned,Bool);if(!fn)fn=dlsym(RTLD_NEXT,"XShmPutImage");Bool r=fn(d,dr,gc,i,sx,sy,dx,dy,w,h,event);if(r)frame(i,w,h);return r;}
int XPutImage(Display*d,Drawable dr,GC gc,XImage*i,int sx,int sy,int dx,int dy,unsigned w,unsigned h){static int(*fn)(Display*,Drawable,GC,XImage*,int,int,int,int,unsigned,unsigned);if(!fn)fn=dlsym(RTLD_NEXT,"XPutImage");int r=fn(d,dr,gc,i,sx,sy,dx,dy,w,h);frame(i,w,h);return r;}

int XStoreName(Display*d,Window w,const char *name){static int(*fn)(Display*,Window,const char*);if(!fn)fn=dlsym(RTLD_NEXT,"XStoreName");if(prev)titles++;return fn(d,w,name);}
