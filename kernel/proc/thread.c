#include "thread.h"
#include "context.h"
#include "scheduler.h"
#include "arch/x86_64/cpu/fpu.h"
#include "arch/x86_64/cpu/per_cpu.h"
#include "mm/heap.h"
#include "sync.h"
#define THREAD_STACK_SIZE 16384u
static uint64_t next_thread_id=1;
static spinlock_t thread_id_lock;
static spinlock_t thread_lifecycle_lock;
static void thread_bootstrap(void) __attribute__((noreturn));
thread_t *thread_create(task_t *task,thread_entry_t entry,void *argument)
{
    if(entry==0 || !x86_fpu_is_initialized())return 0;
    if(task==0)task=task_kernel();
    if(task==0 || !task_acquire(task))return 0;
    thread_t *thread=(thread_t *)heap_calloc(1,sizeof(*thread));
    if(thread==0){(void)task_release(task);return 0;}
    irq_flags_t id_flags=spinlock_lock(&thread_id_lock);
    thread->id=next_thread_id++;
    spinlock_unlock(&thread_id_lock,id_flags);
    if(thread->id==0){(void)heap_free(thread);(void)task_release(task);return 0;}
    thread->entry=entry;
    thread->argument=argument;
    thread->state=THREAD_NEW;
    thread->stack_size=THREAD_STACK_SIZE;
    thread->stack_allocation=heap_alloc(thread->stack_size);
    thread->fpu_allocation=heap_alloc(X86_FPU_STATE_SIZE+X86_FPU_STATE_ALIGNMENT);
    if(thread->stack_allocation==0 || thread->fpu_allocation==0)goto fail;
    uintptr_t fpu=((uintptr_t)thread->fpu_allocation+15u)&~(uintptr_t)15u;
    thread->fpu_state=(void *)fpu;
    x86_fpu_state_init(thread->fpu_state);
    uintptr_t top=((uintptr_t)thread->stack_allocation+thread->stack_size)&~(uintptr_t)15u;
    thread->stack_top=top;
    uintptr_t *frame=(uintptr_t *)(top-9u*8u);
    for(size_t i=0;i<6u;++i)frame[i]=0;
    frame[6]=0x202u;
    frame[7]=(uintptr_t)thread_bootstrap;
    thread->saved_rsp=frame;
    if(!task_attach_thread(task,thread))goto fail;
    (void)task_release(task);
    return thread;
fail:
    if(thread->task==task)(void)task_detach_thread(task,thread);
    if(thread->fpu_allocation!=0)(void)heap_free(thread->fpu_allocation);
    if(thread->stack_allocation!=0)(void)heap_free(thread->stack_allocation);
    (void)heap_free(thread);
    (void)task_release(task);
    return 0;
}
bool thread_start(thread_t *thread)
{
    if(thread==0 || thread->state!=THREAD_NEW)return false;
    return scheduler_make_ready(thread);
}
bool thread_destroy(thread_t *thread)
{
    irq_flags_t flags=spinlock_lock(&thread_lifecycle_lock);
    if(thread==0 || thread==thread_current() ||
       thread->state!=THREAD_TERMINATED || thread->run_next!=0 ||
       thread->wait_next!=0 || thread->task==0){
        spinlock_unlock(&thread_lifecycle_lock,flags);
        return false;
    }
    if(!task_detach_thread(thread->task,thread)){
        spinlock_unlock(&thread_lifecycle_lock,flags);
        return false;
    }
    bool fpu_ok=heap_free(thread->fpu_allocation);
    bool stack_ok=heap_free(thread->stack_allocation);
    bool object_ok=heap_free(thread);
    spinlock_unlock(&thread_lifecycle_lock,flags);
    return fpu_ok && stack_ok && object_ok;
}
thread_t *thread_current(void)
{
    x86_per_cpu_t *cpu=x86_per_cpu_current();
    return cpu!=0?cpu->current_thread:0;
}
static void thread_bootstrap(void)
{
    thread_t *thread=thread_current();
    if(thread==0 || thread->entry==0)thread_exit();
    thread->entry(thread->argument);
    thread_exit();
}
void thread_exit(void)
{
    scheduler_exit_current();
    for(;;)__asm__ volatile("cli; hlt");
}
