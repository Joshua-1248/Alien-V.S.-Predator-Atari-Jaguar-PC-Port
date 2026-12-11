#ifndef AVP_STATIC_WORLD_REUSE_R527_H
#define AVP_STATIC_WORLD_REUSE_R527_H
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
/* Exact keys only. Admit after two identical observations, avoiding full
 * frame copies on continuous movement. Wall depths remain read-only. */
typedef struct AvpStaticWorldKey {
    uint32_t width,height,mw,mh,x,y,angle,level,heading,wide,draw,fog,no_fog;
} AvpStaticWorldKey;
typedef struct AvpStaticWorldReuse {
    AvpStaticWorldKey key;
    unsigned char maze[64u*64u*8u];
    uint32_t *pixels;
    size_t capacity;
    int observed,valid;
    /* R560: separate native provenance from legacy RGB cache entries. */
    uint16_t *native_words;
    unsigned char *native_valid;
    size_t native_capacity;
    int native_mode;
    int rgb_black; /* R596: exact zero RGB snapshot requires no source copy. */
    int black_only_filter; /* R598: separately keyed bilinear zero-world cache. */
    int black_rejected; /* Do not scan a known nonzero filtered key again. */
} AvpStaticWorldReuse;
enum { AVP_WORLD_MISS=0, AVP_WORLD_SAVE=1, AVP_WORLD_REUSE=2 };
static inline void avp_static_world_invalidate(AvpStaticWorldReuse *c)
{ if(c){c->observed=0;c->valid=0;c->black_rejected=0;} }
static inline void avp_static_world_destroy(AvpStaticWorldReuse *c)
{ if(c){free(c->pixels);free(c->native_words);free(c->native_valid);free(c);} }
static inline int avp_static_world_observe_mode(AvpStaticWorldReuse *c,
    const AvpStaticWorldKey *k,const unsigned char *maze,size_t bytes,int native_mode)
{
    if(!c || !k || !maze || !k->mw || !k->mh || k->mw>64u || k->mh>64u ||
       bytes!=(size_t)k->mw*k->mh*8u || bytes>sizeof(c->maze)){
        avp_static_world_invalidate(c);return AVP_WORLD_MISS;
    }
    if(c->observed && c->native_mode==native_mode && !memcmp(&c->key,k,sizeof(*k)) &&
       !memcmp(c->maze,maze,bytes))return c->valid?AVP_WORLD_REUSE:
           (c->black_rejected?AVP_WORLD_MISS:AVP_WORLD_SAVE);
    c->native_mode=native_mode;c->key=*k;memcpy(c->maze,maze,bytes);c->observed=1;c->valid=0;c->black_rejected=0;
    return AVP_WORLD_MISS;
}
static inline int avp_static_world_observe(AvpStaticWorldReuse *c,
    const AvpStaticWorldKey *k,const unsigned char *maze,size_t bytes)
{ return avp_static_world_observe_mode(c,k,maze,bytes,0); }
/* Mode changes always invalidate the old observation, including zero worlds. */
static inline void avp_static_world_set_black_only_filter(AvpStaticWorldReuse *c,int enabled)
{
    if(c && c->black_only_filter!=!!enabled){
        avp_static_world_invalidate(c);c->black_only_filter=!!enabled;
    }
}
static inline int avp_static_world_save_planes(AvpStaticWorldReuse *c,
    const uint32_t *pixels,size_t count,const uint16_t *words,const unsigned char *valid)
{
    if(!c)return 0;
    c->valid=0;
    if(!c->observed || !pixels || !count || c->key.width>2560u ||
       c->key.height>1440u || count!=(size_t)c->key.width*c->key.height ||
       count>2560u*1440u)return 0;
    if(c->native_mode && (!words || !valid))return 0;
    if(c->native_mode && c->native_capacity<count){
        uint16_t *w=(uint16_t*)realloc(c->native_words,count*sizeof(*w));
        if(!w)return 0;
        c->native_words=w;
        unsigned char *v=(unsigned char*)realloc(c->native_valid,(count+7u)/8u);
        if(!v)return 0;
        c->native_valid=v;c->native_capacity=count;
    }
    /* Native provenance is independent of displayed RGB. Keep its existing
     * exact plane storage. For RGB-only worlds classify every byte, including
     * the high byte; never infer black from a sample or the camera pose. */
    c->rgb_black=0;
    if(!c->native_mode){
        static const uint32_t zero[256]={0};
        size_t i=0;
        while(i<count){
            const size_t n=count-i<256u?count-i:256u;
            if(memcmp(pixels+i,zero,n*sizeof(*pixels)))break;
            i+=n;
        }
        if(i==count){c->rgb_black=1;c->valid=1;return 1;}
    }
    /* Filtered scenery retains the old raster path unless every byte was zero. */
    if(c->black_only_filter){c->black_rejected=1;return 0;}
    if(c->capacity<count){
        uint32_t *p=(uint32_t*)realloc(c->pixels,count*sizeof(*p));
        if(!p)return 0;
        c->pixels=p;c->capacity=count;
    }
    memcpy(c->pixels,pixels,count*sizeof(*pixels));
    if(c->native_mode && words && valid){
        memcpy(c->native_words,words,count*sizeof(*words));
        memcpy(c->native_valid,valid,(count+7u)/8u);
    }
    c->valid=1;return 1;
}
static inline int avp_static_world_save(AvpStaticWorldReuse *c,
    const uint32_t *pixels,size_t count)
{ return avp_static_world_save_planes(c,pixels,count,NULL,NULL); }
/* Validate all planes before modifying a destination. On failure the caller
 * rerasterizes both scenery and depth; never restore only RGB in native mode. */
static inline int avp_static_world_restore(AvpStaticWorldReuse *c,
    uint32_t *pixels,size_t count,uint16_t *words,unsigned char *valid)
{
    if(!c || !c->valid || !pixels || !count ||
       count!=(size_t)c->key.width*c->key.height ||
       (!c->rgb_black && (!c->pixels || c->capacity<count)) ||
       c->native_mode!=(words!=NULL) ||
       (c->native_mode && (!valid || !c->native_words || !c->native_valid || c->native_capacity<count)))return 0;
    if(c->rgb_black)memset(pixels,0,count*sizeof(*pixels));
    else memcpy(pixels,c->pixels,count*sizeof(*pixels));
    if(c->native_mode && words && valid){
        memcpy(words,c->native_words,count*sizeof(*words));
        memcpy(valid,c->native_valid,(count+7u)/8u);
    }
    return 1;
}
#endif
