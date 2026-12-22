#include "wait.h"
#include "scheduler.h"
#include "sync.h"
void wait_queue_init(wait_queue_t *queue)
{
    if(queue!=0){queue->head=0;queue->tail=0;}
}
void wait_queue_block_current_locked(wait_queue_t *queue)
{
    thread_t *thread=thread_current();
    if(queue==0 || thread==0 || thread->state!=THREAD_RUNNING)return;
    thread->wait_next=0;
    if(queue->tail!=0)queue->tail->wait_next=thread;
    else queue->head=thread;
    queue->tail=thread;
    scheduler_block_current_locked();
}
bool wait_queue_wake_one_locked(wait_queue_t *queue)
{
    if(queue==0 || queue->head==0 || queue->head->state!=THREAD_BLOCKED)return false;
    thread_t *thread=queue->head;
    queue->head=thread->wait_next;
    if(queue->head==0)queue->tail=0;
    thread->wait_next=0;
    scheduler_make_ready_locked(thread);
    return true;
}
bool wait_queue_wait(wait_queue_t *queue)
{
    if(queue==0 || thread_current()==0)return false;
    irq_flags_t flags=irq_save();
    if((flags&(1ull<<9))==0 || !scheduler_is_started()){
        irq_restore(flags);
        return false;
    }
    wait_queue_block_current_locked(queue);
    irq_restore(flags);
    return true;
}
bool wait_queue_wake_one(wait_queue_t *queue)
{
    irq_flags_t flags=irq_save();
    bool result=wait_queue_wake_one_locked(queue);
    irq_restore(flags);
    return result;
}
size_t wait_queue_wake_all(wait_queue_t *queue)
{
    size_t count=0;
    irq_flags_t flags=irq_save();
    while(wait_queue_wake_one_locked(queue))++count;
    irq_restore(flags);
    return count;
}
