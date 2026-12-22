#include "sync.h"
#include "scheduler.h"
irq_flags_t irq_save(void)
{
    irq_flags_t flags;
    __asm__ volatile("pushfq; popq %0; cli":"=r"(flags)::"memory");
    return flags;
}
void irq_restore(irq_flags_t flags)
{
    if((flags&(1ull<<9))!=0)__asm__ volatile("sti":::"memory");
    else __asm__ volatile("cli":::"memory");
}
void spinlock_init(spinlock_t *lock){if(lock!=0)lock->locked=0;}
irq_flags_t spinlock_lock(spinlock_t *lock)
{
    irq_flags_t flags=irq_save();
    if(lock==0)return flags;
    while(__atomic_exchange_n(&lock->locked,1u,__ATOMIC_ACQUIRE)!=0u)
        __asm__ volatile("pause");
    return flags;
}
void spinlock_unlock(spinlock_t *lock,irq_flags_t flags)
{
    if(lock!=0)__atomic_store_n(&lock->locked,0u,__ATOMIC_RELEASE);
    irq_restore(flags);
}
void mutex_init(mutex_t *mutex)
{
    if(mutex!=0){mutex->owner=0;wait_queue_init(&mutex->waiters);}
}
bool mutex_lock(mutex_t *mutex)
{
    if(mutex==0 || thread_current()==0)return false;
    for(;;){
        irq_flags_t flags=irq_save();
        if((flags&(1ull<<9))==0 || !scheduler_is_started()){
            irq_restore(flags);
            return false;
        }
        thread_t *current=thread_current();
        if(mutex->owner==0){mutex->owner=current;irq_restore(flags);return true;}
        if(mutex->owner==current){irq_restore(flags);return false;}
        wait_queue_block_current_locked(&mutex->waiters);
        irq_restore(flags);
    }
}
bool mutex_unlock(mutex_t *mutex)
{
    if(mutex==0)return false;
    irq_flags_t flags=irq_save();
    if((flags&(1ull<<9))==0 || !scheduler_is_started() ||
       mutex->owner!=thread_current()){
        irq_restore(flags);return false;
    }
    mutex->owner=0;
    (void)wait_queue_wake_one_locked(&mutex->waiters);
    irq_restore(flags);
    return true;
}
