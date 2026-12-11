#define _GNU_SOURCE
#include <X11/Xlib.h>
#include <dlfcn.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/resource.h>
#include <stdint.h>
#include <string.h>
static double first,prev,sum,max,sample_game_cpu,sample_server_cpu;static unsigned frames,over50,over100,titles;static unsigned long long samples,black,clear_pixels,copy_pixels;
static double clock_s(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static double game_cpu(void){struct rusage r;if(getrusage(RUSAGE_SELF,&r)!=0)return -1;return r.ru_utime.tv_sec+r.ru_utime.tv_usec/1e6+r.ru_stime.tv_sec+r.ru_stime.tv_usec/1e6;}
/* Xvfb-only instrumentation; read the private server's CPU ticks, not the
 * user's unrelated desktop or process. Missing PID => unavailable (-1). */
static double server_cpu(void){const char *pid=getenv("AVP_VOID_XSERVER_PID");if(!pid||!*pid)return -1;char path[80],line[4096];snprintf(path,sizeof path,"/proc/%s/stat",pid);FILE *f=fopen(path,"r");if(!f)return -1;char *ok=fgets(line,sizeof line,f);fclose(f);if(!ok)return -1;char *end=strrchr(line,')');if(!end)return -1;char *save=NULL,*tok=strtok_r(end+1," ",&save);unsigned long long ticks=0;for(unsigned field=3;tok&&field<=15;field++,tok=strtok_r(NULL," ",&save))if(field==14||field==15)ticks+=strtoull(tok,NULL,10);long hz=sysconf(_SC_CLK_TCK);return hz>0?(double)ticks/hz:-1;}
static void frame(XImage *im,unsigned w,unsigned h){if(w<1200||h<700)return;double t=clock_s();if(!first){first=t;return;}if(t-first<3)return;
 if(!prev){prev=t;sample_game_cpu=game_cpu();sample_server_cpu=server_cpu();return;}double dt=(t-prev)*1000;prev=t;sum+=dt;if(dt>max)max=dt;if(dt>50)over50++;if(dt>100)over100++;frames++;
 if((frames%16)==0 && im->bits_per_pixel==32){for(unsigned y=0;y<h;y+=32)for(unsigned x=0;x<w;x+=32){uint32_t v=*(uint32_t*)(im->data+y*im->bytes_per_line+x*4);samples++;if((v&0xffffff)==0)black++;}}
 if(sum>15000){double total=game_cpu(),scpu=server_cpu();fprintf(stderr,"VOIDBENCH frames=%u fps=%.2f max_gap_ms=%.3f over50=%u over100=%u black_samples=%llu/%llu game_cpu_s=%.3f title_requests=%u fill_pixels=%llu copy_pixels=%llu sample_game_cpu_s=%.3f sample_xserver_cpu_s=%.3f\n",frames,frames*1000/sum,max,over50,over100,black,samples,total,titles,clear_pixels,copy_pixels,total-sample_game_cpu,(sample_server_cpu<0||scpu<0)?-1:scpu-sample_server_cpu);fflush(stderr);_exit(0);}}
Bool XShmPutImage(Display*d,Drawable dr,GC gc,XImage*i,int sx,int sy,int dx,int dy,unsigned w,unsigned h,Bool event){static Bool(*fn)(Display*,Drawable,GC,XImage*,int,int,int,int,unsigned,unsigned,Bool);if(!fn)fn=dlsym(RTLD_NEXT,"XShmPutImage");Bool r=fn(d,dr,gc,i,sx,sy,dx,dy,w,h,event);if(r)frame(i,w,h);return r;}
int XPutImage(Display*d,Drawable dr,GC gc,XImage*i,int sx,int sy,int dx,int dy,unsigned w,unsigned h){static int(*fn)(Display*,Drawable,GC,XImage*,int,int,int,int,unsigned,unsigned);if(!fn)fn=dlsym(RTLD_NEXT,"XPutImage");int r=fn(d,dr,gc,i,sx,sy,dx,dy,w,h);frame(i,w,h);return r;}

int XStoreName(Display*d,Window w,const char *name){static int(*fn)(Display*,Window,const char*);if(!fn)fn=dlsym(RTLD_NEXT,"XStoreName");if(prev)titles++;return fn(d,w,name);}

int XFillRectangle(Display*d,Drawable dr,GC gc,int x,int y,unsigned w,unsigned h){static int(*fn)(Display*,Drawable,GC,int,int,unsigned,unsigned);if(!fn)fn=dlsym(RTLD_NEXT,"XFillRectangle");if(prev)clear_pixels+=(unsigned long long)w*h;return fn(d,dr,gc,x,y,w,h);}
int XCopyArea(Display*d,Drawable src,Drawable dst,GC gc,int sx,int sy,unsigned w,unsigned h,int dx,int dy){static int(*fn)(Display*,Drawable,Drawable,GC,int,int,unsigned,unsigned,int,int);if(!fn)fn=dlsym(RTLD_NEXT,"XCopyArea");if(prev)copy_pixels+=(unsigned long long)w*h;return fn(d,src,dst,gc,sx,sy,w,h,dx,dy);}
