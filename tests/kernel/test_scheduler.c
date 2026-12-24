#include <stdbool.h>
#include <stdint.h>
#include "proc/scheduler.h"
#include "proc/thread.h"
#include "proc/task.h"
#include "proc/sync.h"
#include "mm/slab.h"
#include "drivers/pci/pci.h"
#include "arch/x86_64/cpu/per_cpu.h"
#include "arch/x86_64/cpu/fpu.h"
#include "debug/serial.h"
#include "test.h"
static volatile uint32_t peer_started,a_done,b_done;
/* Workers set their done flag before returning; poll until the thread
 * has actually reached THREAD_TERMINATED so the assertions below are
 * race-free on a preempting timer. */
static void wait_terminated(thread_t *thread)
{
    while(thread!=0 && thread->state!=THREAD_TERMINATED)scheduler_yield();
}
static volatile uint32_t fpu_a_ok,fpu_b_ok;
static volatile uint64_t progress;
static mutex_t counter_mutex;
static uint32_t protected_counter;
static volatile uint32_t mutex_done;
static volatile uint32_t task_worker_done;
static spinlock_t test_spinlock;
static void worker_a(void *unused)
{
    (void)unused;
    uint32_t mxcsr=0x3f80u;
    __asm__ volatile("ldmxcsr %0"::"m"(mxcsr));
    /* Run at least one iteration even when the peer got scheduled
     * first, so the progress assertion stays deterministic. */
    do {
        ++progress;
        __asm__ volatile ("pause");
    } while(peer_started==0);
    scheduler_yield();
    uint32_t observed=0;
    __asm__ volatile("stmxcsr %0":"=m"(observed));
    fpu_a_ok=(observed==mxcsr);
    a_done=1;
}
static void worker_b(void *unused)
{
    (void)unused;
    uint32_t mxcsr=0x5f80u;
    __asm__ volatile("ldmxcsr %0"::"m"(mxcsr));
    peer_started=1;
    while(a_done==0)scheduler_yield();
    uint32_t observed=0;
    __asm__ volatile("stmxcsr %0":"=m"(observed));
    fpu_b_ok=(observed==mxcsr);
    b_done=1;
}
static void mutex_worker(void *unused)
{
    (void)unused;
    for(unsigned int i=0;i<500u;++i){
        if(!mutex_lock(&counter_mutex))kernel_test_fail(0x4au);
        ++protected_counter;
        scheduler_yield();
        if(!mutex_unlock(&counter_mutex))kernel_test_fail(0x4bu);
        scheduler_yield();
    }
    __atomic_add_fetch(&mutex_done,1u,__ATOMIC_RELEASE);
}
static void task_worker(void *argument)
{
    thread_t *current=thread_current();
    if(current==0 || current->task==0 ||
       current->task->address_space!=argument)kernel_test_fail(0x51u);
    task_worker_done=1u;
}
void kernel_scheduler_test_run(void)
{
    peer_started=a_done=b_done=fpu_a_ok=fpu_b_ok=0;progress=0;
    thread_t *a=thread_create(task_kernel(),worker_a,0);
    thread_t *b=thread_create(task_kernel(),worker_b,0);
    if(a==0 || b==0 || a->state!=THREAD_NEW ||
       !thread_start(a) || thread_start(a) ||
       !thread_start(b))kernel_test_fail(0x42u);
    if(!scheduler_start())kernel_test_fail(0x43u);
    while(a_done==0 || b_done==0)scheduler_yield();
    wait_terminated(a);
    wait_terminated(b);
    if(progress==0 || fpu_a_ok==0 || fpu_b_ok==0 ||
       a->state!=THREAD_TERMINATED || b->state!=THREAD_TERMINATED)
        kernel_test_fail(0x44u);
    if(!thread_destroy(a) || !thread_destroy(b))kernel_test_fail(0x45u);
    x86_per_cpu_t *cpu=x86_per_cpu_current();
    if(!x86_fpu_is_initialized() || cpu==0 || !cpu->initialized ||
       cpu->cpu_id!=0 || cpu->current_thread!=scheduler_current() ||
       cpu->scheduler_ticks==0)kernel_test_fail(0x55u);
    serial_write("RADISHOS:M4:FPU:PASS\n");
    serial_write("RADISHOS:M4:PER_CPU:PASS\n");
    serial_write("RADISHOS:M4:SCHEDULER:PASS\n");

    mutex_init(&counter_mutex);
    protected_counter=0;mutex_done=0;
    if(mutex_lock(&counter_mutex))kernel_test_fail(0x52u);
    spinlock_init(&test_spinlock);
    irq_flags_t flags=spinlock_lock(&test_spinlock);
    spinlock_unlock(&test_spinlock,flags);
    thread_t *c=thread_create(task_kernel(),mutex_worker,0);
    thread_t *d=thread_create(task_kernel(),mutex_worker,0);
    if(c==0 || d==0 || !thread_start(c) || !thread_start(d))
        kernel_test_fail(0x4cu);
    while(__atomic_load_n(&mutex_done,__ATOMIC_ACQUIRE)<2u)scheduler_yield();
    wait_terminated(c);
    wait_terminated(d);
    if(protected_counter!=1000u || !thread_destroy(c) || !thread_destroy(d))
        kernel_test_fail(0x4du);
    serial_write("RADISHOS:M4:SYNC:PASS\n");

    task_worker_done=0;
    task_t *task=task_create((void *)&protected_counter);
    if(task==0 || task->address_space!=(void *)&protected_counter ||
       !task_acquire(task) || task_destroy(task) || !task_release(task))
        kernel_test_fail(0x4eu);
    thread_t *task_thread=thread_create(task,task_worker,(void *)&protected_counter);
    if(task_thread==0 || task_destroy(task) || thread_destroy(task_thread) ||
       !thread_start(task_thread) || thread_start(task_thread))
        kernel_test_fail(0x4fu);
    while(task_worker_done==0)scheduler_yield();
    wait_terminated(task_thread);
    if(task_thread->state!=THREAD_TERMINATED || !thread_destroy(task_thread) ||
       task_release(task) || !task_destroy(task))
        kernel_test_fail(0x50u);
    serial_write("RADISHOS:M4:TASK:PASS\n");

    if(slab_alloc(0)!=0 || slab_alloc(2049u)!=0 ||
       slab_free((void *)&protected_counter))kernel_test_fail(0x53u);
    void *object=slab_alloc(48u);
    if(object==0)kernel_test_fail(0x46u);
    ((volatile uint64_t *)object)[0]=0x4d34534c4142ull;
    if(((volatile uint64_t *)object)[0]!=0x4d34534c4142ull ||
       !slab_free(object) || slab_free(object))kernel_test_fail(0x47u);
    void *reused=slab_alloc(48u);
    if(reused!=object || !slab_free(reused))kernel_test_fail(0x54u);
    serial_write("RADISHOS:M4:SLAB:PASS\n");
    if(pci_device_count()==0 || pci_device_get(0)==0 ||
       pci_device_get(0)->vendor_id==0xffffu)kernel_test_fail(0x48u);
    serial_write("RADISHOS:M4:PCI:PASS\n");
}
