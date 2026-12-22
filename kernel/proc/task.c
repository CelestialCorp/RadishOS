#include "task.h"
#include "thread.h"
#include "mm/heap.h"
static task_t kernel_task;
static uint64_t next_task_id=1;
static bool initialized;
bool task_system_init(void)
{
    kernel_task=(task_t){0};
    kernel_task.id=0;
    kernel_task.kernel_task=true;
    next_task_id=1;
    initialized=true;
    return true;
}
task_t *task_kernel(void){return initialized?&kernel_task:0;}
task_t *task_create(void *address_space)
{
    if(!initialized) return 0;
    task_t *task=(task_t *)heap_calloc(1,sizeof(*task));
    if(task==0) return 0;
    task->id=next_task_id++;
    if(task->id==0){(void)heap_free(task);return 0;}
    task->address_space=address_space;
    return task;
}
bool task_destroy(task_t *task)
{
    if(!initialized || task==0 || task==&kernel_task ||
       task->kernel_task || task->threads!=0) return false;
    return heap_free(task);
}
bool task_attach_thread(task_t *task,struct thread *thread)
{
    if(!initialized || task==0 || thread==0 || thread->task!=0) return false;
    thread->task_next=task->threads;
    task->threads=thread;
    thread->task=task;
    return true;
}
bool task_detach_thread(task_t *task,struct thread *thread)
{
    if(task==0 || thread==0 || thread->task!=task) return false;
    struct thread **cursor=&task->threads;
    while(*cursor!=0 && *cursor!=thread) cursor=&(*cursor)->task_next;
    if(*cursor!=thread) return false;
    *cursor=thread->task_next;
    thread->task_next=0;
    thread->task=0;
    return true;
}
