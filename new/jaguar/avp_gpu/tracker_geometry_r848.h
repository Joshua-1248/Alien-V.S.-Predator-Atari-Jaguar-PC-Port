#ifndef AVP_TRACKER_GEOMETRY_R848_H
#define AVP_TRACKER_GEOMETRY_R848_H
#include <stdint.h>
#include <stddef.h>
#include <math.h>
/* Packet: output crop position, dimensions, two CRY inks, native static/late
 * tile (112x89), then sixteen two-bit geometry samples per word.
 * 0 = original artwork and sweep; 1 = compass. Layer 2 reserved. */
enum { AVP_TRACKER_R848_X=16, AVP_TRACKER_R848_Y=125,
       AVP_TRACKER_R848_W=112, AVP_TRACKER_R848_H=89,
       AVP_TRACKER_R848_HEADER=4, AVP_TRACKER_R848_NATIVE=112*89,
       AVP_TRACKER_R848_MASK=AVP_TRACKER_R848_HEADER+AVP_TRACKER_R848_NATIVE };
static inline unsigned avp_tracker_edge_r848(unsigned n,unsigned out,unsigned native){
    return (unsigned)(((uint64_t)n*out+native-1u)/native);
}
static inline size_t avp_tracker_words_r848(unsigned w,unsigned h){
    unsigned cw=avp_tracker_edge_r848(128,w,320)-avp_tracker_edge_r848(16,w,320);
    unsigned ch=avp_tracker_edge_r848(214,h,228)-avp_tracker_edge_r848(125,h,228);
    return AVP_TRACKER_R848_MASK+((size_t)cw*ch+15u)/16u;
}
static inline void avp_tracker_packet_init_r848(uint32_t *p,unsigned w,unsigned h,uint16_t compass,uint16_t sweep){
    unsigned x=avp_tracker_edge_r848(16,w,320),y=avp_tracker_edge_r848(125,h,228);
    unsigned cw=avp_tracker_edge_r848(128,w,320)-x,ch=avp_tracker_edge_r848(214,h,228)-y;
    p[0]=x|(y<<16);p[1]=cw|(ch<<16);p[2]=compass;p[3]=sweep;
}
static inline unsigned avp_tracker_mask_r848(const uint32_t *p,size_t i){return (p[AVP_TRACKER_R848_MASK+i/16u]>>((i&15u)*2u))&3u;}
static inline void avp_tracker_set_r848(uint32_t *p,size_t i,unsigned layer){
    unsigned s=(unsigned)(i&15u)*2u;uint32_t *v=p+AVP_TRACKER_R848_MASK+i/16u;
    *v=(*v&~(3u<<s))|(layer<<s);
}
static inline uint16_t avp_tracker_sample_r848(const uint32_t *p,unsigned x,unsigned y,unsigned w,unsigned h){
    unsigned x0=p[0]&65535u,y0=p[0]>>16,cw=p[1]&65535u,ch=p[1]>>16;
    if(x<x0||y<y0||x-x0>=cw||y-y0>=ch)return 0;
    unsigned l=avp_tracker_mask_r848(p,(size_t)(y-y0)*cw+x-x0);
    if(l==1u||l==2u)return (uint16_t)p[l+1u];
    unsigned ix=(unsigned)((uint64_t)x*320u/w)-16u,iy=(unsigned)((uint64_t)y*228u/h)-125u;
    if(ix>=112u||iy>=89u)return 0;
    return (uint16_t)p[AVP_TRACKER_R848_HEADER+iy*112u+ix];
}
/* R849: honor the existing HUD texture filter for original art only. */
static inline uint16_t avp_tracker_native_ink_r849(const uint32_t *p,int x,int y){
    x-=16;y-=125;
    if(x<0||x>=112||y<0||y>=89)return 0;
    return (uint16_t)p[AVP_TRACKER_R848_HEADER+y*112+x];
}
static inline unsigned avp_tracker_compass_r849(const uint32_t *p,unsigned x,unsigned y){
    unsigned x0=p[0]&65535u,y0=p[0]>>16,cw=p[1]&65535u,ch=p[1]>>16;
    return x>=x0&&y>=y0&&x-x0<cw&&y-y0<ch && avp_tracker_mask_r848(p,(size_t)(y-y0)*cw+x-x0)==1u;
}
typedef uint32_t (*AvpTrackerBlendR849)(void *,uint32_t,uint16_t);
static inline uint32_t avp_tracker_composite_r849(const uint32_t *p,unsigned x,unsigned y,unsigned w,unsigned h,int linear,uint32_t rgb,AvpTrackerBlendR849 blend,void *ctx){
    if(avp_tracker_compass_r849(p,x,y))return p[2]?blend(ctx,rgb,(uint16_t)p[2]):rgb;
    if(!linear){uint16_t ink=avp_tracker_native_ink_r849(p,(int)((uint64_t)x*320u/w),(int)((uint64_t)y*228u/h));return ink?blend(ctx,rgb,ink):rgb;}
    double tx=((double)x+0.5)*320.0/w-0.5,ty=((double)y+0.5)*228.0/h-0.5;
    int ix=(int)floor(tx),iy=(int)floor(ty);double fx=tx-ix,fy=ty-iy,sum[3]={0,0,0};int changed=0;
    for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
        double wt=(dx?fx:1.0-fx)*(dy?fy:1.0-fy);uint32_t c=rgb;
        uint16_t ink=avp_tracker_native_ink_r849(p,ix+dx,iy+dy);
        if(wt>0.0&&ink){changed=1;c=blend(ctx,rgb,ink);}
        for(unsigned k=0;k<3;k++)sum[k]+=wt*((c>>(k*8u))&255u);
    }
    if(!changed)return rgb;
    return ((uint32_t)(sum[2]+0.5)<<16)|((uint32_t)(sum[1]+0.5)<<8)|(uint32_t)(sum[0]+0.5);
}
/* Raster a one-native-unit wide line at actual output resolution. Native
 * cell clipping is intentional: the late retail brushes own those cells. */
static inline void avp_tracker_line_r848(uint32_t *p,unsigned w,unsigned h,const uint8_t *blocked,
    double x0,double y0,double x1,double y1,unsigned layer){
    unsigned bx=p[0]&65535u,by=p[0]>>16,cw=p[1]&65535u,ch=p[1]>>16;
    double sx=(double)w/320.0,sy=(double)h/228.0;
    int ax=(int)floor((fmin(x0,x1)-0.5)*sx),ay=(int)floor((fmin(y0,y1)-0.5)*sy);
    int ex=(int)ceil((fmax(x0,x1)+0.5)*sx),ey=(int)ceil((fmax(y0,y1)+0.5)*sy);
    if(ax<(int)bx)ax=(int)bx;
    if(ay<(int)by)ay=(int)by;
    if(ex>(int)(bx+cw))ex=(int)(bx+cw);
    if(ey>(int)(by+ch))ey=(int)(by+ch);
    double dx=x1-x0,dy=y1-y0,len=dx*dx+dy*dy;
    for(int y=ay;y<ey;y++)for(int x=ax;x<ex;x++){
        unsigned ix=(unsigned)((uint64_t)(unsigned)x*320u/w)-16u,iy=(unsigned)((uint64_t)(unsigned)y*228u/h)-125u;
        if(ix>=96u||iy>=89u||(blocked&&blocked[iy*112u+ix]))continue;
        double px=((double)x+0.5)/sx-x0,py=((double)y+0.5)/sy-y0;
        double t=len?(px*dx+py*dy)/len:0.0;
        if(t<0.0)t=0.0;
        if(t>1.0)t=1.0;
        double u=px-t*dx,v=py-t*dy;
        if(u*u+v*v<=0.25)avp_tracker_set_r848(p,(size_t)((unsigned)y-by)*cw+(unsigned)x-bx,layer);
    }
}
#endif
