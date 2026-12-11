#include "../native_cry_fp_overlay.h"
#include "jaguar/avp_resources.h"
#include "jaguar/avp_gpu/fp_overlay.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
typedef struct Art {AvpNativeFpImage im;u8 *data,*pal;int x,y;} Art;
static uint64_t checks,writes,source_pixels,transparent,black_words,layer_cases;
static void load(const AvpRomImage *rom,Art *a,int f,int pf,int w,int h,int x,int y,unsigned four){
 size_t n,pn;char tag[5];assert(avp_resources_decode_file(rom,f,tag,&a->data,&n));assert(!strcmp(tag,"GZIP"));
 assert(avp_resources_decode_file(rom,pf,tag,&a->pal,&pn));assert(avp_native_fp_init(&a->im,a->data,n,w,h,four,a->pal,pn));a->x=x+160;a->y=y+114;
 for(unsigned j=0;j<a->im.colors;j++)assert(a->im.palette[j]==((unsigned)a->pal[2*j]*256u+a->pal[2*j+1]));
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){unsigned p=four?((a->data[j*((w+1)/2)+i/2]>>(i%2?0:4))&15u):a->data[j*w+i];assert(p<a->im.colors);source_pixels++;transparent+=!p;black_words+=p&&a->im.palette[p]==0;}
}
static int64_t floor_div(int64_t a,int64_t b){return a>=0?a/b:-((-a+b-1)/b);}
static unsigned lookup(const Art *a,unsigned x,unsigned y,unsigned w,unsigned h,int wide,int ox,int oy,u16 *out){
 unsigned cw=wide?(unsigned)(((uint64_t)h*4u+1u)/3u):w;int64_t left=((int64_t)w-cw)/2;
 int64_t sx=floor_div(((int64_t)x-left)*320,cw)-a->x-ox,sy=(int64_t)y*228/h-a->y-oy;
 if(sx<0||sy<0||sx>=a->im.width||sy>=a->im.height)return 0;
 size_t row=(size_t)sy*(a->im.four_bit?(a->im.width+1u)/2u:a->im.width);
 unsigned pi=a->im.four_bit?((a->data[row+(size_t)sx/2]>>((sx&1)?0:4))&15u):a->data[row+(size_t)sx];
 if(!pi||pi>=a->im.colors)return 0;
 *out=(u16)((unsigned)a->pal[pi*2]*256u+a->pal[pi*2+1]);return 1;
}
static void test(const Art *first,const Art *second,unsigned w,unsigned h,int wide,int ox,int oy){
 size_t n=(size_t)w*h;u32 *rgb=malloc(n*4);u16 *words=malloc(n*2);u8 *valid=malloc((n+7)/8),*cov=calloc(n,1);assert(rgb&&words&&valid&&cov);
 AvpNativeCrySurface s={rgb,words,valid,n};avp_native_cry_begin(&s);
 for(size_t i=0;i<n;i++){words[i]=(u16)(i*31u+0x8000u);rgb[i]=(u32)(i*7919u)&0xffffffu;if(i%3)avp_native_cry_store(&s,i,words[i]);}
 size_t got=avp_native_fp_draw(&s,w,h,&first->im,first->x+ox,first->y+oy,wide,cov);
 if(second)got+=avp_native_fp_draw(&s,w,h,&second->im,second->x+ox,second->y+oy,wide,cov);
 size_t expected=0;
 for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
 size_t i=(size_t)y*w+x;u16 word=(u16)(i*31u+0x8000u);unsigned a=lookup(first,x,y,w,h,wide,ox,oy,&word),b=second?lookup(second,x,y,w,h,wide,ox,oy,&word):0;
 expected+=a+b;assert(cov[i]==(a||b));assert(avp_native_cry_valid(&s,i)==(a||b||i%3));assert(words[i]==word);assert(rgb[i]==((u32)(i*7919u)&0xffffffu));checks++;
 }
 assert(got==expected);writes+=got;layer_cases+=second!=NULL;
 avp_native_cry_publish(&s);for(size_t i=0;i<n;i++)assert(rgb[i]==(avp_native_cry_valid(&s,i)?avp_native_cry_rgb(words[i]):((u32)(i*7919u)&0xffffffu)));
 free(rgb);free(words);free(valid);free(cov);
}
static void synthetic(void){
 u8 p[416]={0},src[320]={0},valid=0,cov[4]={0};p[0]=0xff;p[1]=0xff;p[4]=0x80;src[80]=1;src[160]=2;src[240]=255;
 u32 rgb[4]={1,2,3,4};u16 words[4]={0,0,0,0};AvpNativeCrySurface s={rgb,words,&valid,4};AvpNativeFpImage a;
 assert(!avp_native_fp_init(&a,src,319,320,1,0,p,sizeof p));assert(!avp_native_fp_init(&a,src,320,320,1,0,p,415));
 assert(avp_native_fp_init(&a,src,sizeof src,320,1,0,p,sizeof p));
 assert(avp_native_fp_draw(&s,4,1,&a,0,0,0,cov)==2);assert(!cov[0]&&cov[1]&&cov[2]&&!cov[3]);assert(words[1]==0&&words[2]==0x8000&&avp_native_cry_valid(&s,1));
 for(unsigned alpha=0;alpha<256;alpha++){avp_native_cry_store(&s,2,0x8000);cov[2]=0;u32 bg=avp_native_cry_get_rgb(&s,2),fg=alpha%2?bg:0x123456,want=0;
 for(unsigned sh=0;sh<24;sh+=8)want|=((((bg>>sh)&255u)*(255-alpha)+((fg>>sh)&255u)*alpha+127)/255)<<sh;
 assert(avp_native_fp_rgb(&s,2,fg,alpha,cov)==(alpha!=0));assert(avp_native_cry_get_rgb(&s,2)==want);assert(avp_native_cry_valid(&s,2)==(!alpha));assert(cov[2]==(alpha!=0));}
}
int main(int argc,char **argv){
 assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);AvpRomImage rom={0};rom.size=4194304;rom.data=malloc(rom.size);assert(rom.data&&fread(rom.data,1,rom.size,f)==rom.size&&fgetc(f)==EOF);fclose(f);
 Art bodies[25]={0},flashes[5]={0};
 for(int i=0;i<25;i++){AvpFpOverlayDesc d;assert(avp_gpu_fp_overlay_desc(i,&d));load(&rom,&bodies[i],d.file,d.palette_file,d.width,d.height,d.x_offset,d.y_offset,0);}
 for(int i=0;i<5;i++){AvpFpUseOverlayDesc d;assert(avp_gpu_fp_use_overlay_desc(i,&d));load(&rom,&flashes[i],d.file,d.palette_file,d.width,d.height,d.x_offset,d.y_offset,1);}
 const unsigned sizes[][3]={{320,228,0},{160,114,0},{853,607,0},{1920,1080,1},{2560,1440,1}};
 for(unsigned k=0;k<5;k++){for(int i=0;i<25;i++)test(&bodies[i],NULL,sizes[k][0],sizes[k][1],sizes[k][2],i%7-3,i%5-2);for(int i=0;i<5;i++)test(&flashes[i],&bodies[i==0?0:i<3?4:6],sizes[k][0],sizes[k][1],sizes[k][2],i-2,2-i);}
 synthetic();for(int i=0;i<25;i++){free(bodies[i].data);free(bodies[i].pal);}for(int i=0;i<5;i++){free(flashes[i].data);free(flashes[i].pal);}free(rom.data);
 printf("bodies=25 flashes=5 source_pixels=%"PRIu64" transparent_indices=%"PRIu64" opaque_zero_words=%"PRIu64"\n",source_pixels,transparent,black_words);
 printf("framebuffer_pixels=%"PRIu64" covered_writes=%"PRIu64" layered_cases=%"PRIu64" alpha_cases=256\n",checks,writes,layer_cases);puts("PASS: native words, clipping, widescreen, flash/body order, RGB fallback, opaque black and invalid resources");return 0;
}
