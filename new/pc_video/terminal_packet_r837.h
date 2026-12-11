/* Native CTEXT and byte-packed indexed artwork planes, then palette and placement. */
#ifndef AVP_TERMINAL_PACKET_R837_H
#define AVP_TERMINAL_PACKET_R837_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define AVP_TERM_W_R837 320u
#define AVP_TERM_H_R837 421u
#define AVP_TERM_WORDS_R837 (AVP_TERM_W_R837*AVP_TERM_H_R837)
typedef struct { const uint8_t *data; size_t size; unsigned w,h; int x,y; } AvpTerminalLayerR837;
static inline void avp_terminal_packet_r837(uint32_t *out,const uint32_t *text,const uint32_t *palette,
    int pal_valid,uint32_t fallback,const AvpTerminalLayerR837 layers[3]){
    memcpy(out,text,320u*240u*sizeof(*out));
    memset(out+320u*240u,0,(AVP_TERM_WORDS_R837-320u*240u)*sizeof(*out));
    uint32_t *meta=out+320u*420u;
    if(pal_valid&&palette)memcpy(meta,palette,256u*sizeof(*meta));
    meta[256]=fallback;
    for(unsigned i=0;i<3;i++){
        const AvpTerminalLayerR837 *l=&layers[i];
        if(!pal_valid||!palette||!l->data||!l->w||!l->h||l->w>320u||l->h>240u||l->size<(size_t)l->w*l->h)continue;
        uint32_t *dst=out+320u*(240u+60u*i);const size_t n=(size_t)l->w*l->h;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        memcpy(dst,l->data,n);
#else
        for(size_t j=0;j<n;j++)dst[j/4u]|=(uint32_t)l->data[j]<<((j%4u)*8u);
#endif
        meta[257u+4u*i]=l->w;meta[258u+4u*i]=l->h;
        meta[259u+4u*i]=(uint32_t)l->x;meta[260u+4u*i]=(uint32_t)l->y;
    }
}
#endif
