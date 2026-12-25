#include "task.h"
#include "thread.h"
#include "mm/heap.h"
#include "sync.h"
static task_t kernel_task;
static uint64_t next_task_id=1;
static bool initialized;
static spinlock_t task_lock;
bool task_system_init(void)
{
    kernel_task=(task_t){0};
    kernel_task.id=0;
    kernel_task.references=1;
    kernel_task.kernel_task=true;
    next_task_id=1;
    spinlock_init(&task_lock);
    initialized=true;
    return true;
}
task_t *task_kernel(void){return initialized?&kernel_task:0;}
task_t *task_create(void *address_space)
{
    if(!initialized)return 0;
    task_t *task=(task_t *)heap_calloc(1,sizeof(*task));
    if(task==0)return 0;
    irq_flags_t flags=spinlock_lock(&task_lock);
    /* PID identity must never be reused (ADR 0020): refuse new tasks
     * once the counter is exhausted instead of wrapping to 1. */
    if(next_task_id==0){spinlock_unlock(&task_lock,flags);(void)heap_free(task);return 0;}
    task->id=next_task_id++;
    spinlock_unlock(&task_lock,flags);
    if(task->id==0){(void)heap_free(task);return 0;}
    task->references=1;
    task->address_space=address_space;
    return task;
}
bool task_acquire(task_t *task)
{
    if(!initialized || task==0)return false;
    irq_flags_t flags=spinlock_lock(&task_lock);
    if(task->destroying || task->references==UINT32_MAX){
        spinlock_unlock(&task_lock,flags);
        return false;
    }
    ++task->references;
    spinlock_unlock(&task_lock,flags);
    return true;
}
bool task_release(task_t *task)
{
    if(!initialized || task==0)return false;
    irq_flags_t flags=spinlock_lock(&task_lock);
    if(task->references<=1){
        spinlock_unlock(&task_lock,flags);
        return false;
    }
    --task->references;
    spinlock_unlock(&task_lock,flags);
    return true;
}
bool task_destroy(task_t *task)
{
    if(!initialized || task==0)return false;
    irq_flags_t flags=spinlock_lock(&task_lock);
    if(task==&kernel_task || task->kernel_task || task->destroying ||
       task->threads!=0 || task->references!=1){
        spinlock_unlock(&task_lock,flags);
        return false;
    }
    task->destroying=true;
    task->references=0;
    spinlock_unlock(&task_lock,flags);
    if(heap_free(task))return true;
    flags=spinlock_lock(&task_lock);
    task->references=1;
    task->destroying=false;
    spinlock_unlock(&task_lock,flags);
    return false;
}
bool task_attach_thread(task_t *task,struct thread *thread)
{
    if(!initialized || task==0 || thread==0)return false;
    irq_flags_t flags=spinlock_lock(&task_lock);
    if(task->destroying || thread->task!=0){
        spinlock_unlock(&task_lock,flags);
        return false;
    }
    thread->task_next=task->threads;
    task->threads=thread;
    thread->task=task;
    spinlock_unlock(&task_lock,flags);
    return true;
}
bool task_detach_thread(task_t *task,struct thread *thread)
{
    if(task==0 || thread==0)return false;
    irq_flags_t flags=spinlock_lock(&task_lock);
    if(thread->task!=task){
        spinlock_unlock(&task_lock,flags);
        return false;
    }
    struct thread **cursor=&task->threads;
    while(*cursor!=0 && *cursor!=thread)cursor=&(*cursor)->task_next;
    if(*cursor!=thread){
        spinlock_unlock(&task_lock,flags);
        return false;
    }
    *cursor=thread->task_next;
    thread->task_next=0;
    thread->task=0;
    spinlock_unlock(&task_lock,flags);
    return true;
}
