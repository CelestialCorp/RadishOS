#include "slab.h"
#include "heap.h"
#include <stdint.h>
#define SLAB_BLOCK_SIZE 4096u
#define SLAB_CACHE_COUNT 8u
#define SLAB_MAGIC 0x534c41424d344f53ull
static const size_t sizes[SLAB_CACHE_COUNT]={16u,32u,64u,128u,256u,512u,1024u,2048u};
typedef struct slab_page slab_page_t;
typedef struct { size_t object_size; slab_page_t *pages; } slab_cache_t;
struct slab_page {
    uint64_t magic;
    unsigned int cache_index;
    size_t object_size,capacity,free_count;
    void *free_list;
    void *allocation;
    slab_page_t *next;
};
static slab_cache_t caches[SLAB_CACHE_COUNT];
static bool initialized;
static uintptr_t irq_disable(void)
{
    uintptr_t f;__asm__ volatile("pushfq; popq %0; cli":"=r"(f)::"memory");return f;
}
static void irq_restore_local(uintptr_t f)
{
    if((f&(1u<<9))!=0)__asm__ volatile("sti":::"memory");
    else __asm__ volatile("cli":::"memory");
}
bool slab_init(void)
{
    if(initialized)return true;
    if(!heap_init())return false;
    for(size_t i=0;i<SLAB_CACHE_COUNT;++i){caches[i].object_size=sizes[i];caches[i].pages=0;}
    initialized=true;return true;
}
static slab_page_t *new_page(size_t index)
{
    void *raw=heap_alloc(SLAB_BLOCK_SIZE);
    if(raw==0)return 0;
    slab_page_t *page=(slab_page_t *)raw;
    uintptr_t start=((uintptr_t)(page+1)+15u)&~(uintptr_t)15u;
    size_t object_size=(sizes[index]+15u)&~(size_t)15u;
    size_t capacity=(SLAB_BLOCK_SIZE-(size_t)(start-(uintptr_t)raw))/object_size;
    if(capacity==0){(void)heap_free(raw);return 0;}
    page->magic=SLAB_MAGIC;page->cache_index=(unsigned int)index;
    page->object_size=object_size;page->capacity=capacity;page->free_count=capacity;
    page->allocation=raw;page->next=caches[index].pages;page->free_list=0;
    for(size_t i=0;i<capacity;++i){
        void *object=(void *)(start+i*object_size);
        *(void **)object=page->free_list;page->free_list=object;
    }
    caches[index].pages=page;return page;
}
void *slab_alloc(size_t size)
{
    if(!initialized || size==0 || size>sizes[SLAB_CACHE_COUNT-1u])return 0;
    size_t index=0;while(index+1u<SLAB_CACHE_COUNT && size>sizes[index])++index;
    uintptr_t flags=irq_disable();
    slab_page_t *page=caches[index].pages;
    while(page!=0 && (page->magic!=SLAB_MAGIC || page->free_list==0))page=page->next;
    if(page==0)page=new_page(index);
    void *object=0;
    if(page!=0 && page->magic==SLAB_MAGIC && page->free_list!=0){
        object=page->free_list;page->free_list=*(void **)object;--page->free_count;
    }
    irq_restore_local(flags);return object;
}
bool slab_free(void *pointer)
{
    if(!initialized || pointer==0)return false;
    uintptr_t flags=irq_disable();
    for(size_t i=0;i<SLAB_CACHE_COUNT;++i){
        for(slab_page_t *page=caches[i].pages;page!=0;page=page->next){
            if(page->magic!=SLAB_MAGIC)continue;
            uintptr_t start=((uintptr_t)(page+1)+15u)&~(uintptr_t)15u;
            uintptr_t end=start+page->capacity*page->object_size;
            uintptr_t p=(uintptr_t)pointer;
            if(p<start || p>=end || ((p-start)%page->object_size)!=0)continue;
            for(void *free_object=page->free_list;free_object!=0;free_object=*(void **)free_object){
                if(free_object==pointer){irq_restore_local(flags);return false;}
            }
            if(page->free_count>=page->capacity){irq_restore_local(flags);return false;}
            *(void **)pointer=page->free_list;page->free_list=pointer;++page->free_count;
            irq_restore_local(flags);return true;
        }
    }
    irq_restore_local(flags);return false;
}
