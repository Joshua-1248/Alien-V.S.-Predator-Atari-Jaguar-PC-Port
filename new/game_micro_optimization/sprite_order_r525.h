#ifndef AVP_SPRITE_ORDER_R525_H
#define AVP_SPRITE_ORDER_R525_H
#include <math.h>
#include <stddef.h>
#include <string.h>

/* Stable descending distance, including original slot order at equal keys. */
static inline void avp_sprite_order_insertion(double *d,unsigned *o,unsigned n)
{
    for(unsigned i=1;i<n;++i){
        const double di=d[i];const unsigned oi=o[i];unsigned j=i;
        while(j&&d[j-1u]<di){d[j]=d[j-1u];o[j]=o[j-1u];--j;}
        d[j]=di;o[j]=oi;
    }
}

static inline void avp_sprite_order_merge(double *d,unsigned *o,
    double *td,unsigned *to,unsigned n)
{
    if(n<=16u){avp_sprite_order_insertion(d,o,n);return;}
    const unsigned mid=n/2u;
    avp_sprite_order_merge(d,o,td,to,mid);
    avp_sprite_order_merge(d+mid,o+mid,td,to,n-mid);
    if(!(d[mid-1u]<d[mid]))return;
    unsigned i=0,j=mid,k=0;
    while(i<mid&&j<n){
        const unsigned s=d[i]<d[j]?j++:i++;
        td[k]=d[s];to[k++]=o[s];
    }
    while(i<mid){td[k]=d[i];to[k++]=o[i++];}
    while(j<n){td[k]=d[j];to[k++]=o[j++];}
    memcpy(d,td,(size_t)n*sizeof(*d));
    memcpy(o,to,(size_t)n*sizeof(*o));
}

/* A NaN can interrupt the legacy insertion loop; a merge sort would
 * rearrange keys across that barrier. Preserve the exact old behavior. */
static inline void avp_sprite_order_hybrid(double *d,unsigned *o,
    double *td,unsigned *to,unsigned n)
{
    if(n<128u){avp_sprite_order_insertion(d,o,n);return;}
    for(unsigned i=0;i<n;++i)if(isnan(d[i])){
        avp_sprite_order_insertion(d,o,n);return;
    }
    avp_sprite_order_merge(d,o,td,to,n);
}
#endif
