/* Mock Vulkan allocation/command boundary tests: no GPU execution claim. */
#include "pc/pc_vulkan_hybrid_stream.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct Mem { size_t size; unsigned type,mapped; unsigned char *data; } Mem;
typedef struct Buf { size_t size; VkBufferUsageFlags usage; Mem *mem; } Buf;
static unsigned layout,fail_local,fail_host,fail_stage,live_mem,live_buf,copies,barriers;
static VkBuffer copied_src,copied_dst;
static VkDeviceSize copied_bytes;
#define HOST (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
#define LOCAL VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceMemoryProperties(VkPhysicalDevice g,VkPhysicalDeviceMemoryProperties *p){
    (void)g;memset(p,0,sizeof *p);p->memoryTypeCount=2;
    p->memoryTypes[0].propertyFlags=HOST;
    p->memoryTypes[1].propertyFlags=layout==1?HOST|LOCAL:layout==2?HOST:LOCAL;
}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateBuffer(VkDevice d,const VkBufferCreateInfo *i,const VkAllocationCallbacks *a,VkBuffer *out){
    (void)d;(void)a;if(fail_stage&&i->usage==VK_BUFFER_USAGE_TRANSFER_SRC_BIT)return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    Buf *b=calloc(1,sizeof *b);assert(b);b->size=i->size;b->usage=i->usage;*out=(VkBuffer)b;live_buf++;return VK_SUCCESS;
}
VKAPI_ATTR void VKAPI_CALL vkGetBufferMemoryRequirements(VkDevice d,VkBuffer b,VkMemoryRequirements *r){(void)d;*r=(VkMemoryRequirements){((Buf*)b)->size,4,3};}
VKAPI_ATTR VkResult VKAPI_CALL vkAllocateMemory(VkDevice d,const VkMemoryAllocateInfo *i,const VkAllocationCallbacks *a,VkDeviceMemory *out){
    (void)d;(void)a;if((i->memoryTypeIndex==1&&layout!=2&&fail_local)||((i->memoryTypeIndex==0||layout==2)&&fail_host))return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    Mem *m=calloc(1,sizeof *m);assert(m);m->size=i->allocationSize;m->type=i->memoryTypeIndex;m->data=calloc(1,m->size);assert(m->data);*out=(VkDeviceMemory)m;live_mem++;return VK_SUCCESS;
}
VKAPI_ATTR VkResult VKAPI_CALL vkBindBufferMemory(VkDevice d,VkBuffer b,VkDeviceMemory m,VkDeviceSize o){(void)d;assert(o==0);((Buf*)b)->mem=(Mem*)m;return VK_SUCCESS;}
VKAPI_ATTR VkResult VKAPI_CALL vkMapMemory(VkDevice d,VkDeviceMemory h,VkDeviceSize o,VkDeviceSize n,VkMemoryMapFlags f,void **out){(void)d;(void)f;Mem *m=(Mem*)h;assert(!m->mapped&&o+n<=m->size);assert(m->type==0||layout!=0);m->mapped=1;*out=m->data+o;return VK_SUCCESS;}
VKAPI_ATTR void VKAPI_CALL vkUnmapMemory(VkDevice d,VkDeviceMemory h){(void)d;Mem *m=(Mem*)h;assert(m->mapped);m->mapped=0;}
VKAPI_ATTR void VKAPI_CALL vkDestroyBuffer(VkDevice d,VkBuffer h,const VkAllocationCallbacks *a){(void)d;(void)a;assert(h&&live_buf);free((Buf*)h);live_buf--;}
VKAPI_ATTR void VKAPI_CALL vkFreeMemory(VkDevice d,VkDeviceMemory h,const VkAllocationCallbacks *a){(void)d;(void)a;Mem *m=(Mem*)h;assert(!m->mapped&&live_mem);free(m->data);free(m);live_mem--;}
VKAPI_ATTR void VKAPI_CALL vkCmdCopyBuffer(VkCommandBuffer c,VkBuffer a,VkBuffer b,uint32_t count,const VkBufferCopy *r){
    (void)c;assert(count==1&&!r->srcOffset&&!r->dstOffset);assert(((Buf*)a)->usage&VK_BUFFER_USAGE_TRANSFER_SRC_BIT);assert(((Buf*)b)->usage&VK_BUFFER_USAGE_TRANSFER_DST_BIT);assert(r->size<=((Buf*)a)->size&&r->size<=((Buf*)b)->size);copies++;copied_src=a;copied_dst=b;copied_bytes=r->size;
}
VKAPI_ATTR void VKAPI_CALL vkCmdPipelineBarrier(VkCommandBuffer c,VkPipelineStageFlags src,VkPipelineStageFlags dst,VkDependencyFlags flags,uint32_t mc,const VkMemoryBarrier *m,uint32_t bc,const VkBufferMemoryBarrier *b,uint32_t ic,const VkImageMemoryBarrier *i){
    (void)c;(void)flags;(void)m;(void)i;assert(src==VK_PIPELINE_STAGE_TRANSFER_BIT&&dst==VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT&&!mc&&bc==1&&!ic);assert(b->srcAccessMask==VK_ACCESS_TRANSFER_WRITE_BIT&&b->dstAccessMask==VK_ACCESS_SHADER_READ_BIT&&b->buffer==copied_dst&&b->size==copied_bytes);assert(b->srcQueueFamilyIndex==VK_QUEUE_FAMILY_IGNORED&&b->dstQueueFamilyIndex==VK_QUEUE_FAMILY_IGNORED);barriers++;
}
/* No foreground in this test; real geometry destructor is linked. */
void avp_vk_uploaded_r32_dispose(VkDevice d,AvpVkUploadedR32 *o){(void)d;assert(!o->image);}
static void submit(AvpVkHybridStream *s){
    assert(copied_src==s->geometry_staging&&copied_dst==s->geometry.buffer);memcpy(((Buf*)copied_dst)->mem->data,((Buf*)copied_src)->mem->data,copied_bytes);avp_vk_hybrid_stream_geometry_submitted(s);
}
int main(void){
    AvpVkHybridStream s={0};VkDevice d=(VkDevice)1;VkPhysicalDevice g=(VkPhysicalDevice)1;VkCommandBuffer c=(VkCommandBuffer)1;
    unsigned char wire[8192];memset(wire,0x37,sizeof wire);int rebuilt=0;unsetenv("AVP_VULKAN_DEVICE_LOCAL_GEOMETRY");
    assert(avp_vk_hybrid_stream_geometry(g,d,wire,64,1,&s,&rebuilt)&&rebuilt&&s.geometry_staging&&s.geometry_dirty&&s.geometry_device_local&&live_mem==2&&live_buf==2);
    assert(!memcmp(s.geometry_mapped,wire,64));avp_vk_hybrid_stream_record_geometry(c,&s);assert(copies==1&&barriers==1&&s.geometry_dirty);
    /* Recorded but abandoned: identical immutable serial still needs copy. */
    assert(avp_vk_hybrid_stream_geometry(g,d,wire,64,1,&s,&rebuilt)&&!rebuilt&&!s.geometry_bytes_written&&s.geometry_dirty);avp_vk_hybrid_stream_record_geometry(c,&s);assert(copies==2&&barriers==2);submit(&s);assert(!s.geometry_dirty&&!memcmp(((Buf*)s.geometry.buffer)->mem->data,wire,64));
    assert(avp_vk_hybrid_stream_geometry(g,d,wire,64,1,&s,&rebuilt)&&!s.geometry_dirty);avp_vk_hybrid_stream_record_geometry(c,&s);assert(copies==2);
    wire[5]=0x93;assert(avp_vk_hybrid_stream_geometry(g,d,wire,64,2,&s,&rebuilt)&&!rebuilt&&s.geometry_dirty);avp_vk_hybrid_stream_record_geometry(c,&s);submit(&s);assert(!memcmp(((Buf*)s.geometry.buffer)->mem->data,wire,64));
    VkBuffer old=s.geometry.buffer;fail_local=fail_host=1;assert(!avp_vk_hybrid_stream_geometry(g,d,wire,sizeof wire,3,&s,&rebuilt)&&s.geometry.buffer==old&&live_mem==2&&live_buf==2);fail_local=fail_host=0;
    assert(avp_vk_hybrid_stream_geometry(g,d,wire,sizeof wire,3,&s,&rebuilt)&&rebuilt&&s.geometry_dirty&&live_buf==2&&live_mem==2);avp_vk_hybrid_stream_record_geometry(c,&s);submit(&s);assert(!memcmp(((Buf*)s.geometry.buffer)->mem->data,wire,sizeof wire));avp_vk_hybrid_stream_dispose(d,&s);assert(!live_mem&&!live_buf);
    layout=1;assert(avp_vk_hybrid_stream_geometry(g,d,wire,64,1,&s,&rebuilt)&&s.geometry_device_local&&!s.geometry_staging&&!s.geometry_dirty&&live_mem==1);avp_vk_hybrid_stream_dispose(d,&s);assert(!live_mem&&!live_buf);
    layout=0;fail_stage=1;assert(avp_vk_hybrid_stream_geometry(g,d,wire,64,1,&s,&rebuilt)&&!s.geometry_device_local&&!s.geometry_staging&&live_mem==1&&live_buf==1);avp_vk_hybrid_stream_dispose(d,&s);fail_stage=0;assert(!live_mem&&!live_buf);
    fail_local=1;assert(avp_vk_hybrid_stream_geometry(g,d,wire,64,1,&s,&rebuilt)&&!s.geometry_device_local&&!s.geometry_staging);avp_vk_hybrid_stream_dispose(d,&s);fail_local=0;
    setenv("AVP_VULKAN_DEVICE_LOCAL_GEOMETRY","0",1);assert(avp_vk_hybrid_stream_geometry(g,d,wire,64,1,&s,&rebuilt)&&!s.geometry_device_local&&!s.geometry_staging);avp_vk_hybrid_stream_dispose(d,&s);unsetenv("AVP_VULKAN_DEVICE_LOCAL_GEOMETRY");
    layout=2;assert(avp_vk_hybrid_stream_geometry(g,d,wire,64,1,&s,&rebuilt)&&!s.geometry_device_local&&!s.geometry_staging);avp_vk_hybrid_stream_dispose(d,&s);assert(!live_mem&&!live_buf);
    puts("R781 Vulkan geometry residency: staged/direct/fallback, abandoned submit, mutation, resize, allocation failure and disposal PASS (mock Vulkan)");return 0;
}
