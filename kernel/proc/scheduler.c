#include "scheduler.h"
#include "context.h"
#include "task.h"
#include "sync.h"
#include "arch/x86_64/cpu/fpu.h"
#include "arch/x86_64/cpu/per_cpu.h"
#include "arch/x86_64/cpu/tss.h"
static thread_t bootstrap_thread;
static thread_t *idle_thread;
static thread_t *ready_head,*ready_tail;
static bool initialized,started;
static void idle_entry(void *unused)
{
    (void)unused;
    for(;;)__asm__ volatile("sti; hlt");
}
static void enqueue_locked(thread_t *thread)
{
    thread->run_next=0;
    if(ready_tail!=0) ready_tail->run_next=thread;
    else ready_head=thread;
    ready_tail=thread;
}
static thread_t *dequeue_locked(void)
{
    thread_t *thread=ready_head;
    if(thread!=0){
        ready_head=thread->run_next;
        if(ready_head==0)ready_tail=0;
        thread->run_next=0;
    }
    return thread;
}
static void schedule_locked(bool requeue_current)
{
    thread_t *old=scheduler_current();
    if(old!=0 && old->state==THREAD_RUNNING && requeue_current){
        old->state=THREAD_READY;
        if(old!=idle_thread)enqueue_locked(old);
    }
    thread_t *next=dequeue_locked();
    if(next==0)next=idle_thread;
    if(next==0)return;
    if(next==old){
        next->state=THREAD_RUNNING;
        return;
    }
    if(old!=0 && old->fpu_state!=0)x86_fpu_save(old->fpu_state);
    next->state=THREAD_RUNNING;
    x86_per_cpu_set_current(next);
    if(next->stack_top!=0)x86_tss_set_rsp0(next->stack_top);
    if(next->fpu_state!=0)x86_fpu_restore(next->fpu_state);
    if(old!=0)context_switch(&old->saved_rsp,next->saved_rsp);
}
bool scheduler_init(void)
{
    initialized=false;started=false;ready_head=ready_tail=0;idle_thread=0;
    if(!x86_per_cpu_init() || !x86_fpu_init() || !task_system_init())return false;
    bootstrap_thread=(thread_t){0};
    bootstrap_thread.id=0;
    bootstrap_thread.state=THREAD_RUNNING;
    bootstrap_thread.task=task_kernel();
    const x86_tss_t *tss=x86_tss_get();
    if(tss==0 || tss->rsp0==0)return false;
    bootstrap_thread.stack_top=(uintptr_t)tss->rsp0;
    static uint8_t boot_fpu[X86_FPU_STATE_SIZE] __attribute__((aligned(16)));
    bootstrap_thread.fpu_state=boot_fpu;
    x86_fpu_state_init(boot_fpu);
    x86_per_cpu_set_current(&bootstrap_thread);
    idle_thread=thread_create(task_kernel(),idle_entry,0);
    if(idle_thread==0)return false;
    idle_thread->state=THREAD_READY;
    initialized=true;
    return true;
}
bool scheduler_start(void)
{
    if(!initialized)return false;
    started=true;
    return true;
}
bool scheduler_is_initialized(void){return initialized;}
bool scheduler_is_started(void){return started;}
thread_t *scheduler_current(void){return thread_current();}
bool scheduler_make_ready(thread_t *thread)
{
    if(!initialized || thread==0)return false;
    irq_flags_t flags=irq_save();
    if(thread->state!=THREAD_NEW && thread->state!=THREAD_BLOCKED){
        irq_restore(flags);return false;
    }
    scheduler_make_ready_locked(thread);
    irq_restore(flags);
    return thread->state==THREAD_READY;
}
void scheduler_make_ready_locked(thread_t *thread)
{
    if(thread==0 || (thread->state!=THREAD_NEW && thread->state!=THREAD_BLOCKED))return;
    thread->state=THREAD_READY;
    enqueue_locked(thread);
}
void scheduler_yield(void)
{
    if(!initialized || !started)return;
    irq_flags_t flags=irq_save();
    schedule_locked(true);
    irq_restore(flags);
}
void scheduler_tick(void)
{
    if(!initialized || !started)return;
    irq_flags_t flags=irq_save();
    x86_per_cpu_t *cpu=x86_per_cpu_current();
    if(cpu!=0)++cpu->scheduler_ticks;
    if(ready_head!=0)schedule_locked(true);
    irq_restore(flags);
}
void scheduler_block_current_locked(void)
{
    thread_t *current=scheduler_current();
    if(current==0 || current==idle_thread)return;
    current->state=THREAD_BLOCKED;
    schedule_locked(false);
}
void scheduler_exit_current(void)
{
    (void)irq_save();
    thread_t *current=scheduler_current();
    if(current==0 || current==idle_thread)
        for(;;)__asm__ volatile("cli; hlt");
    current->state=THREAD_TERMINATED;
    schedule_locked(false);
    for(;;)__asm__ volatile("cli; hlt");
}
