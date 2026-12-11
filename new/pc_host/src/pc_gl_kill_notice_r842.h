#ifndef AVP_GL_KILL_NOTICE_R842_H
#define AVP_GL_KILL_NOTICE_R842_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
/* Original HUD font: 512-bit rows, 13-pixel character advance, 12 visible
 * columns, 19 rows. Two lines, four packed words per row. */
typedef struct AvpGLKillNoticeR842 {uint32_t row[152];int x[2];unsigned ink;} AvpGLKillNoticeR842;
static inline int avp_gl_kill_glyph_r842(unsigned char c){return c>='A'&&c<='Z'?c-'A':c>='0'&&c<='9'?27+c-'0':-1;}
static inline int avp_gl_kill_notice_r842(AvpGLKillNoticeR842 *n,const unsigned char *font,size_t bytes,unsigned kind,unsigned player,int human,unsigned ink){
    if(!n||!font||bytes<64u*19u||(kind!=1&&kind!=2)||player<1||player>999||!ink)return 0;
    memset(n,0,sizeof *n);n->ink=ink;char label[16];snprintf(label,sizeof label,"PLAYER %u",player);
    const char *lines[2]={kind==1?"KILLED":"KILLED BY",label};
    for(unsigned i=0;i<2;i++){unsigned len=(unsigned)strlen(lines[i]);if(len>9)return 0;n->x[i]=(human?64:70)+(192-(int)(len*13u))/2;
        for(unsigned j=0;j<len;j++){int glyph=avp_gl_kill_glyph_r842((unsigned char)lines[i][j]);if(glyph<0)continue;
            for(unsigned y=0;y<19;y++)for(unsigned x=0;x<12;x++){unsigned src=(unsigned)glyph*13u+x,dst=j*13u+x;
                if(font[y*64u+src/8u]&(0x80u>>(src&7u)))n->row[(i*19u+y)*4u+dst/32u]|=1u<<(dst&31u);}
        }
    }return 1;
}
static inline int avp_gl_kill_pixel_r842(const AvpGLKillNoticeR842 *n,int x,int y){int line=y>=87?1:0;int yy=y-(line?87:64),xx=x-n->x[line];return yy>=0&&yy<19&&xx>=0&&xx<128&&((n->row[(line*19+yy)*4+xx/32]>>(xx&31))&1u);}
#endif
